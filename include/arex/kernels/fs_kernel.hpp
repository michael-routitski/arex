#ifndef AREX_KERNELS_FS_KERNEL_HPP
#define AREX_KERNELS_FS_KERNEL_HPP

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace arex::kernels {

inline constexpr std::size_t fs_attribute_text_capacity = 11;
inline constexpr std::size_t fs_timestamp_text_capacity = 17;

enum class FsEntryType : std::uint8_t {
    Unknown = 0,
    Regular,
    Directory,
    Symlink,
    Other
};

struct FsEntry {
    std::string name;
    FsEntryType type{FsEntryType::Unknown};
    std::uintmax_t size{0};
    std::uint64_t device{0};
    std::array<char, fs_attribute_text_capacity> attributes{};
    std::array<char, fs_timestamp_text_capacity> created_text{};
    std::array<char, fs_timestamp_text_capacity> modified_text{};
};

class FsKernel {
public:
    [[nodiscard]] bool exists(
        const std::filesystem::path& path,
        std::error_code& ec
    ) const;
    [[nodiscard]] bool is_directory(
        const std::filesystem::path& path,
        std::error_code& ec
    ) const;
    [[nodiscard]] bool is_regular_file(
        const std::filesystem::path& path,
        std::error_code& ec
    ) const;
    [[nodiscard]] bool enumerate_directory(
        const std::filesystem::path& path,
        std::vector<FsEntry>& entries
    ) const;
    [[nodiscard]] bool enumerate_directory_basic(
        const std::filesystem::path& path,
        std::vector<FsEntry>& entries
    ) const;
    [[nodiscard]] bool read_file(
        const std::filesystem::path& path,
        std::vector<char>& bytes
    ) const;
    [[nodiscard]] bool read_file(
        const std::filesystem::path& path,
        std::size_t max_bytes,
        std::vector<char>& bytes
    ) const;
    [[nodiscard]] bool create_file(
        const std::filesystem::path& path,
        std::error_code& ec
    ) const;
    [[nodiscard]] bool create_directory(
        const std::filesystem::path& path,
        std::error_code& ec
    ) const;
    [[nodiscard]] bool remove_file(
        const std::filesystem::path& path,
        std::error_code& ec
    ) const;
    [[nodiscard]] std::uintmax_t remove_all(
        const std::filesystem::path& path,
        std::error_code& ec
    ) const;
    [[nodiscard]] bool rename(
        const std::filesystem::path& source,
        const std::filesystem::path& destination,
        std::error_code& ec
    ) const;
    [[nodiscard]] bool copy(
        const std::filesystem::path& source,
        const std::filesystem::path& destination,
        bool recursive,
        bool copy_symlinks,
        std::error_code& ec
    ) const;
    [[nodiscard]] bool copy_to_clipboard(
        const std::string& text
    ) const;

    [[nodiscard]] std::filesystem::path current_path(
        std::error_code& ec
    ) const;
    [[nodiscard]] std::filesystem::path canonical(
        const std::filesystem::path& path,
        std::error_code& ec
    ) const;
    [[nodiscard]] std::filesystem::path absolute(
        const std::filesystem::path& path,
        std::error_code& ec
    ) const;
    [[nodiscard]] std::filesystem::path weakly_canonical(
        const std::filesystem::path& path,
        std::error_code& ec
    ) const;
    [[nodiscard]] std::filesystem::path relative(
        const std::filesystem::path& path,
        const std::filesystem::path& base,
        std::error_code& ec
    ) const;
};

} // namespace arex::kernels

#endif // AREX_KERNELS_FS_KERNEL_HPP
