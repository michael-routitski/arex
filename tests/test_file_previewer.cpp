#include <arex/file_previewer.hpp>
#include <arex/fs_manager.hpp>
#include <cassert>
#include <fstream>
#include <iostream>

int main() {
    const std::filesystem::path test_file = "test_preview.txt";
    {
        std::ofstream out(test_file);
        for (int i = 1; i <= 30; ++i) {
            out << "Line " << i << ": High-performance C++ preview\n";
        }
    }

    arex::FsManager fs_manager;
    arex::FilePreviewer previewer(fs_manager, 5, 1024);
    std::vector<char> buffer;
    arex::PreviewResult result;

    const bool success = previewer.preview_file(test_file, buffer, result);
    assert(success && "File preview failed");
    assert(!result.is_binary && "File should not be detected as binary");
    assert(result.lines.size() == 5 && "Should preview exactly 5 lines");
    assert(result.has_overflow && "File preview should report remaining lines");

    std::cout << "[Previewer Test] Previewed " << result.lines.size() << " lines:\n";
    for (const auto line : result.lines) {
        std::cout << "  " << line << "\n";
    }

    arex::PreviewResult entire_result;
    const bool entire_success =
        previewer.read_entire_file(test_file, buffer, entire_result);
    assert(entire_success && "Full file read failed");
    assert(!entire_result.is_binary &&
           "Full file should not be detected as binary");
    assert(!entire_result.is_empty &&
           "Full file should not be detected as empty");
    assert(entire_result.lines.size() == 30 &&
           "Full file read should return every text line");
    assert(!entire_result.has_overflow &&
           "Full file read should not report bounded overflow");

    std::filesystem::remove(test_file);

    std::cout << "[Test Passed] test_file_previewer\n";
    return 0;
}