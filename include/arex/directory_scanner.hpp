#ifndef AREX_DIRECTORY_SCANNER_HPP
#define AREX_DIRECTORY_SCANNER_HPP

#include <arex/terminal_constants.hpp>

#include <cstdint>
#include <array>
#include <filesystem>
#include <string>
#include <vector>

namespace arex {

class FsManager;

inline constexpr std::size_t directory_scanner_initial_item_capacity = 256;
inline constexpr std::size_t directory_scanner_fallback_path_capacity = 4096;

enum class FileType : std::uint8_t {
    Unknown = 0,
    Regular,
    Directory,
    Symlink,
    Other
};

struct DirectoryItem {
    std::string name;
    FileType type{FileType::Unknown};
    std::uint32_t directory_id{0};
    std::array<char, terminal_constants::ATTRIBUTE_TEXT_CAPACITY>
        attributes{};
    std::array<char, terminal_constants::TIMESTAMP_TEXT_CAPACITY>
        created_text{};
    std::array<char, terminal_constants::TIMESTAMP_TEXT_CAPACITY>
        modified_text{};
    std::uintmax_t file_size{0};
    std::uint64_t loc_count{0};
    std::size_t longest_name{0};
    std::size_t name_width{0};
};

class DirectoryScanner {
public:
    explicit DirectoryScanner(
        FsManager& fs_manager,
        std::size_t initial_item_capacity =
            directory_scanner_initial_item_capacity
    );
    ~DirectoryScanner() = default;

    DirectoryScanner(const DirectoryScanner&) = delete;
    DirectoryScanner& operator=(const DirectoryScanner&) = delete;

    DirectoryScanner(DirectoryScanner&&) noexcept = default;
    DirectoryScanner& operator=(DirectoryScanner&&) noexcept = default;

    [[nodiscard]] bool scan(const std::filesystem::path& path, std::vector<DirectoryItem>& out_items);

private:
    FsManager* _fs_manager{nullptr};
};

} // namespace arex

#endif // AREX_DIRECTORY_SCANNER_HPP