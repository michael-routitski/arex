#include <arex/directory_scanner.hpp>
#include <arex/fs_manager.hpp>

namespace arex {

DirectoryScanner::DirectoryScanner(
    FsManager& fs_manager,
    std::size_t initial_item_capacity
) : _fs_manager(&fs_manager) {
    (void)initial_item_capacity;
}

bool DirectoryScanner::scan(
    const std::filesystem::path& path,
    std::vector<DirectoryItem>& out_items
) {
    return _fs_manager->scan_directory(path, out_items);
}

} // namespace arex
