#include <array>
#include <set>
#include <string>
#include <string_view>
#include <thread>
#include <windows.h>

#include "core/error.hpp"
#include "core/files.hpp"
#include "core/scope.hpp"
#include "testing/testing.hpp"

namespace crystal {
    namespace {
        struct Files : testing::Suite<Files> {
            static void an_embedded_file_is_read_until_one_on_disk_replaces_it() {
                testing::expect_equal(files::read("notes/hello.txt").value(), "embedded");

                files::write("notes/hello.txt", "on disk");
                testing::expect_equal(files::read("notes/hello.txt").value(), "on disk");
            }

            static void a_listing_joins_the_files_on_disk_with_the_embedded_ones() {
                files::write("notes/extra.cfg", "");
                files::write("notes/deeper/skipped.txt", "");
                files::write("elsewhere.txt", "");

                testing::expect_equal(files::listed("notes"), std::set<std::string>{"notes/extra.cfg", "notes/hello.txt"});
            }

            static void a_file_is_saved_at_any_path_with_the_folders_that_lead_to_it() {
                files::save(files::root() / "saved" / "deep" / "note.txt", "first");
                files::save(files::root() / "saved" / "deep" / "note.txt", "second");

                testing::expect_equal(files::read("saved/deep/note.txt").value(), "second");
                testing::expect_equal(files::listed("saved/deep"), std::set<std::string>{"saved/deep/note.txt"});
            }

            [[=testing::Panics{"cannot write"}]] static void a_file_that_cannot_be_written_panics() {
                files::write("taken", "a file where a folder is asked for");
                files::write("taken/inner.txt", "text");
            }

            static void a_file_that_is_nowhere_reads_as_nothing() {
                testing::expect(not files::exists("nowhere.txt"), "no file");
                testing::expect(not files::read("nowhere.txt"), "no text");
                testing::expect(files::listed("nowhere").empty(), "nothing listed");
            }

            static void embedded_files_preserve_empty_and_utf8_contents_and_distinct_names() {
                testing::expect_equal(files::read("assets/a-b.txt").value(), "");
                testing::expect_equal(files::read("assets/a_b.txt").value(), "\xc3\xa9\n");
            }

            static void concurrent_saves_publish_complete_files() {
                const std::string first(200000uz, 'a');
                const std::string second(300000uz, 'b');
                files::write("shared.txt", first);
                std::jthread author{[&] {
                    for (auto round = 0; round < 12; ++round) {
                        files::write("shared.txt", second);
                    }
                }};
                for (auto round = 0; round < 12; ++round) {
                    const auto contents = files::read("shared.txt");
                    testing::expect(contents == first or contents == second, "a complete version of the file");
                    files::write("shared.txt", first);
                }
                author.join();

                testing::expect_equal(files::listed("."), std::set<std::string>{"./shared.txt"});
            }

            static void a_replacement_leaves_open_readers_on_the_previous_file() {
                const auto file = files::root() / "pinned.txt";
                files::save(file, "before");
                const auto handle = ::CreateFileW(
                    file.c_str(),
                    GENERIC_READ,
                    FILE_SHARE_READ | FILE_SHARE_DELETE,
                    nullptr,
                    OPEN_EXISTING,
                    FILE_ATTRIBUTE_NORMAL,
                    nullptr
                );
                testing::expect(handle != INVALID_HANDLE_VALUE, "an open reader");
                const auto reader = unique_resource{handle, ::CloseHandle};

                files::save(file, "after");
                std::array<char, 10> buffer{};
                DWORD read{};
                checked<LastError>(::ReadFile, reader.get(), buffer.data(), DWORD{10}, &read, nullptr);

                testing::expect_equal(std::string_view{buffer.data(), read}, "before");
                testing::expect_equal(files::read("pinned.txt"), "after");
            }
        };
    }
}
