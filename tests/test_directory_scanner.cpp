#include <arex/directory_scanner.hpp>
#include <arex/fs_manager.hpp>
#include <arex/settings.hpp>
#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <string_view>
#include <sys/stat.h>

int main() {
    const std::filesystem::path temp =
        std::filesystem::temp_directory_path() /
        ("arex_directory_metadata_" +
         std::to_string(
             std::chrono::steady_clock::now()
                 .time_since_epoch()
                 .count()
         ));
    std::filesystem::create_directories(temp);
    const std::filesystem::path file = temp / "sample.txt";
    {
        std::ofstream stream(file);
        stream << "metadata";
    }
    ::chmod(file.c_str(), 0640);
    const std::filesystem::path cpp_file =
        temp / "sample.cpp";
    {
        std::ofstream stream(cpp_file);
        stream << "int main() {\n"
                  "\n"
                  "// comment\n"
                  "return 0;\n"
                  "}\n";
    }

    const std::filesystem::path directory = temp / "sample-dir";
    std::filesystem::create_directory(directory);
    ::chmod(directory.c_str(), 0750);
    const std::filesystem::path nested = temp / "nested";
    std::filesystem::create_directories(nested);
    {
        std::ofstream stream(
            nested / "deep-file-name-much-longer-than-root.txt"
        );
        stream << "nested";
    }

    arex::FsManager fs_manager;
    std::vector<arex::kernels::FsEntry> basic_entries;
    assert(fs_manager.enumerate_directory_basic(
               temp,
               basic_entries
           ));
    for (const arex::kernels::FsEntry& entry : basic_entries) {
        assert(entry.attributes[0] == '\0');
        assert(entry.created_text[0] == '\0');
        assert(entry.modified_text[0] == '\0');
    }
    arex::DirectoryScanner scanner(fs_manager);
    arex::settings().set_loc_scan_include_comments_check(false);
    std::vector<arex::DirectoryItem> items;
    const bool success = scanner.scan(temp, items);
    assert(success && "Directory scan failed");
    assert(!items.empty() && "Directory listing should not be empty");

    bool saw_file = false;
    bool saw_directory = false;
    for (const auto& item : items) {
        assert(item.attributes[0] != '\0');
        assert(item.attributes[10] == '\0');
        assert(item.created_text[0] != '\0');
        assert(item.modified_text[0] != '\0');
        assert(item.longest_name == 10);
        if (item.name == "sample.txt") {
            saw_file = true;
            assert(item.file_size == 8);
            assert(std::string_view(
                       item.attributes.data(),
                       10
                   ) == "-rw-r-----");
        }
        if (item.name == "sample.cpp") {
            assert(item.loc_count == 4);
        }
        if (item.name == "sample-dir") {
            saw_directory = true;
            assert(std::string_view(
                       item.attributes.data(),
                       10
                   ) == "drwxr-x---");
        }
    }
    assert(saw_file);
    assert(saw_directory);

    std::error_code ec;
    std::filesystem::remove_all(temp, ec);
    return 0;
}