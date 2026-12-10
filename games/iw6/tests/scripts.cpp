#include <cstddef>
#include <cstdint>
#include <ranges>
#include <string>
#include <utility>
#include <vector>
#include <xsk/gsc/engine/iw6_pc.hpp>

#include "core/files.hpp"
#include "testing/testing.hpp"

namespace crystal {
    namespace {
        using Included = std::pair<xsk::gsc::buffer, std::vector<std::uint8_t>>;

        struct Scripts : testing::Suite<Scripts> {
            static void every_embedded_gsc_script_parses() {
                xsk::gsc::iw6_pc::context context{xsk::gsc::instance::server};
                std::size_t parsed{};

                context.init(xsk::gsc::build::prod, [](const xsk::gsc::context*, const std::string&) {
                    return Included{};
                });

                for (const auto& [path, text] : files::embedded) {
                    if (path.ends_with(".gsc")) {
                        std::vector<std::uint8_t> source{std::from_range, text};

                        testing::expect(context.parser().parse_source(std::string{path}, source) != nullptr, path);
                        ++parsed;
                    }
                }

                testing::expect(parsed > 0uz, "scripts to parse");
            }
        };
    }
}
