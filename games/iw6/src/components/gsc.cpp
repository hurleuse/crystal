#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <filesystem>
#include <functional>
#include <iterator>
#include <optional>
#include <ranges>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>
#include <xsk/gsc/engine/iw6_pc.hpp>

#include "core/bytes.hpp"
#include "core/error.hpp"
#include "core/files.hpp"
#include "core/log.hpp"
#include "core/ranges.hpp"
#include "core/reflect.hpp"
#include "core/text.hpp"
#include "game/assets.hpp"
#include "game/game.hpp"
#include "game/gsc.hpp"
#include "game/structs/assets.hpp"
#include "memory/address.hpp"
#include "memory/hook.hpp"
#include "memory/patch.hpp"
#include "plan.hpp"

namespace crystal {
    namespace {
        using Included = std::pair<xsk::gsc::buffer, std::vector<std::uint8_t>>;

        struct Loaded {
            std::string name;
            std::span<const std::uint8_t> code;
            xsk::gsc::assembly::ptr assembly;
        };

        struct Site {
            std::string spelled;
            std::string location;
            bool calls;
        };

        struct BuiltinKind {
            std::uint16_t first_id;
            std::uint16_t last_id;
            std::array<memory::Symbol<std::int32_t>, 2> table_references;
            void (xsk::gsc::context::*declare)(const std::string&, std::uint16_t);
        };

        constexpr std::string_view extension{".gsc"};

        constexpr auto builtin_kinds = std::to_array<BuiltinKind>({
            {
                .first_id = 0x0001,
                .last_id = 0x7FFF,
                .table_references = game::scr_function_table_references,
                .declare = &xsk::gsc::context::func_add,
            },
            {
                .first_id = 0x8000,
                .last_id = 0xFFFF,
                .table_references = game::scr_method_table_references,
                .declare = &xsk::gsc::context::meth_add,
            },
        });

        std::optional<std::size_t> script_memory_mark{};
        std::deque<memory::Patch> replaced_functions{};
        std::span<void*> builtin_table{};
        std::deque<Loaded> loaded_scripts{};

        [[nodiscard]] Included unpacked(const game::ScriptFile& compiled) {
            const game::RawFile packed{
                .name = compiled.name,
                .compressed_len = compiled.compressed_len,
                .len = compiled.len,
                .buffer = compiled.buffer,
            };

            auto stack = std::vector<std::uint8_t>(static_cast<std::size_t>(compiled.len) + 1);
            memory::original<game::db_get_raw_buffer>(&packed, reinterpret_cast<char*>(stack.data()), compiled.len + 1);
            stack.pop_back();

            return {{compiled.bytecode, static_cast<std::size_t>(compiled.bytecode_len)}, std::move(stack)};
        }

        [[nodiscard]] Included read(const xsk::gsc::context* const tokens, const std::string& name) {
            if (const auto text = files::read(name)) {
                return {{}, {std::from_range, *text}};
            }

            const auto script = name.substr(0uz, name.rfind('.'));
            const auto id = tokens->token_id(script);
            const auto asset = id != 0 ? decimal(id) : script;
            const auto* const stock = assets::stock(game::XAssetType::scriptfile, asset.c_str()).scriptfile;

            return stock != nullptr ? unpacked(*stock) : Included{};
        }

        struct Context : xsk::gsc::iw6_pc::context {
            Context() : xsk::gsc::iw6_pc::context{xsk::gsc::instance::server} {
                init(xsk::gsc::build::prod, read);

                std::array<std::uint16_t, builtin_kinds.size()> ids{};
                std::ranges::transform(builtin_kinds, ids.begin(), &BuiltinKind::last_id);

                for (const auto& [name, handler] : gsc::builtins) {
                    const auto kind = handler.index();
                    const auto id = ids[kind]--;

                    std::invoke(builtin_kinds[kind].declare, *this, std::string{name}, id);

                    builtin_table[id] = std::visit(
                        [](const auto run) {
                            return reinterpret_cast<void*>(run);
                        },
                        handler
                    );
                }
            }
        };

        [[nodiscard]] Context& context() {
            static Context instance{};

            return instance;
        }

        [[nodiscard]] std::string token_name(const std::string_view asset) {
            const auto id = from_decimal<std::uint32_t>(asset);

            return id ? context().token_name(*id) : std::string{asset};
        }

        [[nodiscard]] std::optional<std::string> source_of(const std::string_view asset) {
            auto file = formatted("{}{}", token_name(asset), extension);

            return files::exists(file) ? std::optional{std::move(file)} : std::nullopt;
        }

        [[nodiscard]] std::optional<const Loaded&> script_holding(const std::uint8_t* const place) {
            const auto holds = [place](const std::span<const std::uint8_t> code) {
                const auto offset = memory::Address{place} - memory::Address{code.data()};

                return offset >= 0 and offset < std::ssize(code);
            };

            if (const auto known = loaded_scripts | find_if(holds, &Loaded::code)) {
                return known;
            }

            const auto bytecode = [](const game::ScriptFile* const script) {
                return std::span<const std::uint8_t>{script->bytecode, static_cast<std::size_t>(script->bytecode_len)};
            };

            return (assets::loaded<game::ScriptFile>(game::XAssetType::scriptfile) | find_if(holds, bytecode))
                .transform([](const game::ScriptFile* const script) -> const Loaded& {
                    const auto [code, stack] = unpacked(*script);

                    loaded_scripts.push_back({
                        .name = token_name(script->name),
                        .code = std::span{code.data, code.size},
                        .assembly = context().disassembler().disassemble(
                            code.data,
                            code.size,
                            stack.data(),
                            stack.size()
                        ),
                    });

                    return loaded_scripts.back();
                });
        }

        [[nodiscard]] std::optional<Site> site_before(const char* const position) {
            const auto* const place = reinterpret_cast<const std::uint8_t*>(position) - 1;

            return script_holding(place).and_then([place](const Loaded& script) {
                const auto offset = static_cast<std::size_t>(place - script.code.data());
                const auto covers = [offset](const auto& part) {
                    return offset - part->index < part->size;
                };

                return (script.assembly->functions | find_if(covers)).and_then([&](const auto& function) {
                    return (function->instructions | find_if(covers)).transform([&](const auto& instruction) {
                        const auto& [index, size, source, opcode, operands] = *instruction;
                        const auto& [line, column] = source;
                        const auto opcode_name = context().opcode_name(opcode);

                        return Site{
                            .spelled = std::views::concat(std::views::single(opcode_name), operands) | joined(" "),
                            .location = line != 0
                                ? formatted("    {}:{}:{} in {}", script.name, line, column, function->name)
                                : formatted("    {} in {}", script.name, function->name),
                            .calls = offset + 1uz == index + size and opcode_name.starts_with("OP_Script"),
                        };
                    });
                });
            });
        }

        void report(
            const std::string_view problem,
            const char* const position,
            const std::string_view passed = {},
            const std::span<const std::string> trace = {}
        ) {
            const auto site = site_before(position);
            const auto spelled = site.transform(&Site::spelled).value_or("an unknown position");
            const auto headline = formatted("{} at {}{}", problem, spelled, passed);

            log::error(
                "{}",
                std::views::concat(std::views::single(headline), site.transform(&Site::location), trace) | joined("\n")
            );
        }

        void report_error() {
            const auto& vm = *game::scr_vm_pub.get();

            const auto parameters = std::views::iota(0u, vm.outparamcount)
                | std::views::transform([&vm](const std::uint32_t index) {
                    const auto& [held, type] = *(vm.top - index);
                    const auto pointed = type == game::ScrVariableType::pointer;

                    return reflect::enum_name(pointed ? game::get_object_type(held.pointer) : type).value_or("unknown");
                })
                | joined(", ");

            std::vector<std::string> trace{};

            for (const auto& frame : std::span{vm.function_frame_start, vm.function_frame} | std::views::reverse) {
                auto caller = site_before(frame.fs.pos);

                if (not caller or not caller->calls) {
                    break;
                }

                trace.push_back(std::move(caller->location));
            }

            const auto passed = vm.outparamcount != 0 ? formatted(" ({})", parameters) : std::string{};

            report("script error", game::scr_function_stack.get()->pos, passed, trace);
        }

        [[nodiscard]] game::ScriptFile* compile(const char* const asset, std::string source) {
            static game::ScriptFile file{};
            static std::string failure{};

            // allow crash-only: the script compiler reports a bad script by throwing
            try {
                context().cleanup();

                std::vector<std::uint8_t> text{std::from_range, *files::read(source)};
                auto assembly = context().compiler().compile(source, text);
                const auto [bytecode, stack, _] = context().assembler().assemble(*assembly);

                script_memory_mark = script_memory_mark.value_or(*game::script_memory_high_position.get());

                auto* const placed = static_cast<std::uint8_t*>(
                    game::pmem_alloc_from_source(bytecode.size, 32uz, game::PMemType::high, game::PMemSource::script)
                );

                std::ranges::copy(std::span{bytecode.data, bytecode.size}, placed);

                if (const std::filesystem::path script{source}; script.parent_path() == assets::custom_directory) {
                    const memory::Address program{*game::scr_program_buffer.get()};
                    const auto stem = narrow(script.stem().native());

                    for (const auto& function : assembly->functions) {
                        gsc::register_function(
                            formatted("{}::{}", stem, function->name),
                            static_cast<std::int32_t>(memory::Address{placed + function->index} - program)
                        );
                    }
                }

                loaded_scripts.push_back({
                    .name = std::move(source),
                    .code = std::span{placed, bytecode.size},
                    .assembly = std::move(assembly),
                });

                file = {
                    .name = asset,
                    .compressed_len = 0,
                    .len = static_cast<std::int32_t>(stack.size),
                    .bytecode_len = static_cast<std::int32_t>(bytecode.size),
                    .buffer = reinterpret_cast<const char*>(stack.data),
                    .bytecode = placed,
                };

                return &file;
            } catch (const std::runtime_error& error) {
                failure = formatted("cannot compile {}: {}", source, error.what());
            }

            game::com_error(game::ErrorCode::drop, "%s", failure.c_str());
            panic("com_error returned from a drop");
        }

        void run_entry_point(const std::string_view label) {
            const auto entry = formatted("::{}", label);

            for (const auto& name : gsc::functions | std::views::keys) {
                if (name.ends_with(entry)) {
                    gsc::call(gsc::level, name);
                }
            }
        }

        struct Gsc : Component<Gsc> {
            struct Hooks {
                static std::int32_t db_is_x_asset_default(const auto next) {
                    const auto [type, name] = next.arguments;

                    return type == game::XAssetType::scriptfile and source_of(name) ? 0 : next();
                }

                static void db_get_raw_buffer(const auto next) {
                    const auto [file, buffer, _] = next.arguments;

                    if (file->compressed_len != 0) {
                        return next();
                    }

                    *std::ranges::copy_n(file->buffer, file->len, buffer).out = '\0';
                }

                static void scr_free_scripts(const auto next) {
                    if (script_memory_mark) {
                        *game::script_memory_high_position.get() = *std::exchange(script_memory_mark, std::nullopt);
                    }

                    // Restore patches in reverse order so overlapping replacements unwind cleanly.
                    while (not replaced_functions.empty()) {
                        replaced_functions.pop_back();
                    }

                    gsc::scripts.cancel();
                    gsc::functions.clear();
                    loaded_scripts.clear();
                    next();
                }

                static void gscr_post_load_scripts(const auto next) {
                    for (const auto& script : assets::custom_scripts(extension)) {
                        game::scr_load_script(script.c_str());
                    }

                    next();
                }

                static void vm_execute_error_reset(const auto next) {
                    report_error();
                    next();
                }

                static void scr_link_failures(const char* const operand) {
                    report("script link error: unknown function", operand + 1);
                }

                static void scr_load_game_type(const auto next) {
                    run_entry_point("main");
                    next();
                }

                static void scr_startup_game_type(const auto next) {
                    run_entry_point("init");
                    next();
                }
            };

            struct Assets {
                static std::optional<game::XAssetHeader> scriptfile(const char* const asset) {
                    return source_of(asset).transform([asset](std::string source) {
                        return game::XAssetHeader{.scriptfile = compile(asset, std::move(source))};
                    });
                }
            };

            struct Builtins {
                static void replace_function(const gsc::Function target, const gsc::Function replacement) {
                    const memory::Address origin{target.position};
                    const auto offset = memory::Address{replacement.position} - (origin + 1uz + sizeof(std::int32_t));

                    std::ignore = script_holding(reinterpret_cast<const std::uint8_t*>(target.position));

                    replaced_functions.emplace_back(
                        origin,
                        bytes_of(context().opcode_id(xsk::gsc::opcode::OP_jump), static_cast<std::int32_t>(offset))
                    );
                }
            };

            static void post_unpack() {
                builtin_table = memory::allocate_near<void*>(game::image_base, 0x10000uz);

                for (const auto& [first_id, _, references, _] : builtin_kinds) {
                    const auto rva = memory::Address{&builtin_table[first_id]} - game::image_base;

                    for (const auto reference : references) {
                        memory::write(reference.get(), bytes_of(static_cast<std::int32_t>(rva)));
                    }
                }
            }
        };
    }
}
