#ifndef AREX_FS_MANAGER_HPP
#define AREX_FS_MANAGER_HPP

#include <arex/directory_scanner.hpp>
#include <arex/kernels/fs_kernel.hpp>
#include <arex/settings.hpp>

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace arex {

class FsManager {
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
    [[nodiscard]] bool scan_directory(
        const std::filesystem::path& path,
        std::vector<DirectoryItem>& items
    ) const;
    [[nodiscard]] bool enumerate_directory(
        const std::filesystem::path& path,
        std::vector<kernels::FsEntry>& entries
    ) const;
    [[nodiscard]] bool enumerate_directory_basic(
        const std::filesystem::path& path,
        std::vector<kernels::FsEntry>& entries
    ) const;

    [[nodiscard]] bool is_valid_name(
        std::string_view name
    ) noexcept;
    [[nodiscard]] bool is_protected_path(
        const std::filesystem::path& path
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
    [[nodiscard]] bool move(
        const std::filesystem::path& source,
        const std::filesystem::path& destination,
        std::error_code& ec
    ) const;
    [[nodiscard]] bool copy(
        const std::filesystem::path& source,
        const std::filesystem::path& destination,
        bool recursive,
        std::error_code& ec
    ) const;
    [[nodiscard]] bool copy_to_clipboard(
        const std::string& text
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
    [[nodiscard]] std::uint64_t count_loc_file(
        const std::filesystem::path& path,
        std::string_view name
    ) const;
    [[nodiscard]] std::uint64_t count_loc_file(
        const std::filesystem::path& path,
        std::string_view name,
        std::vector<char>& bytes
    ) const;

    [[nodiscard]] std::filesystem::path current_path(
        std::error_code& ec
    ) const;
    [[nodiscard]] std::filesystem::path canonical(
        const std::filesystem::path& path,
        std::error_code& ec
    ) const;
    [[nodiscard]] std::filesystem::path relative(
        const std::filesystem::path& path,
        const std::filesystem::path& base,
        std::error_code& ec
    ) const;

private:
    kernels::FsKernel _kernel;
};

} // namespace arex

#endif // AREX_FS_MANAGER_HPP
