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
        };
    }
}
