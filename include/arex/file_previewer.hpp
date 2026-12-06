#ifndef AREX_FILE_PREVIEWER_HPP
#define AREX_FILE_PREVIEWER_HPP

#include <cstddef>
#include <filesystem>
#include <string_view>
#include <vector>

namespace arex {

class FsManager;

inline constexpr std::size_t file_previewer_default_max_lines = 16;
inline constexpr std::size_t file_previewer_default_max_bytes = 16384;
inline constexpr std::size_t file_previewer_binary_sample_size = 512;

struct PreviewResult {
    std::vector<std::string_view> lines;
    bool is_binary{false};
    bool is_empty{false};
    bool has_overflow{false};
    std::size_t bytes_read{0};
};

class FilePreviewer {
public:
    explicit FilePreviewer(
        FsManager& fs_manager,
        std::size_t max_lines =
            file_previewer_default_max_lines,
        std::size_t max_bytes =
            file_previewer_default_max_bytes
    );
    ~FilePreviewer() = default;

    FilePreviewer(const FilePreviewer&) = delete;
    FilePreviewer& operator=(const FilePreviewer&) = delete;

    FilePreviewer(FilePreviewer&&) noexcept = default;
    FilePreviewer& operator=(FilePreviewer&&) noexcept = default;

    // out_buffer must remain alive while using out_result.lines 
    [[nodiscard]] bool preview_file(
        const std::filesystem::path& path,
        std::vector<char>& out_buffer,
        PreviewResult& out_result
    );
    [[nodiscard]] bool read_entire_file(
        const std::filesystem::path& path,
        std::vector<char>& out_buffer,
        PreviewResult& out_result
    );

private:
    std::size_t _max_lines{
        file_previewer_default_max_lines
    };
    std::size_t _max_bytes{
        file_previewer_default_max_bytes
    };
    FsManager* _fs_manager{nullptr};
};

} // namespace arex

#endif // AREX_FILE_PREVIEWER_HPP