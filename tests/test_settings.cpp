#include <arex/settings.hpp>
#include <arex/fs_manager.hpp>

#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>

int main() {
    const std::filesystem::path path =
        std::filesystem::temp_directory_path() /
        ("arex_settings_" +
         std::to_string(
             std::chrono::steady_clock::now()
                 .time_since_epoch()
                 .count()
         ) +
         ".cpp");
    {
        std::ofstream output(path, std::ios::binary);
        output <<
            "int main() {\n"
            "\n"
            "// comment\n"
            "int value = 1; // trailing\n"
            "/* block\n"
            "block comment\n"
            "*/ int other = 2;\n";
    }

    arex::Settings& settings = arex::settings();
    assert(settings.matches_loc_extension("main.cpp"));
    assert(!settings.matches_loc_extension("main.cpp.txt"));

    settings.set_loc_scan_include_comments_check(false);
    arex::FsManager fs_manager;
    assert(fs_manager.count_loc_file(path, "main.cpp") == 6);

    settings.set_loc_scan_include_comments_check(true);
    assert(fs_manager.count_loc_file(path, "main.cpp") == 3);

    std::filesystem::remove(path);
    return 0;
}
