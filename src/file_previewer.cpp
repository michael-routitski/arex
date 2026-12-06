#include <arex/file_previewer.hpp>
#include <arex/fs_manager.hpp>

#include <algorithm>
#include <cstring>

namespace arex {

namespace {

inline bool detect_binary(const char* data, std::size_t len) {
    const std::size_t sample_size =
        std::min<std::size_t>(
            len,
            file_previewer_binary_sample_size
        );
    return std::memchr(data, 0, sample_size) != nullptr;
}

} // namespace

FilePreviewer::FilePreviewer(
    FsManager& fs_manager,
    std::size_t max_lines,
    std::size_t max_bytes
) : _max_lines(max_lines),
    _max_bytes(max_bytes),
    _fs_manager(&fs_manager) {}

bool FilePreviewer::preview_file(
    const std::filesystem::path& path,
    std::vector<char>& out_buffer,
    PreviewResult& out_result
) {
    out_result.lines.clear();
    out_result.is_binary = false;
    out_result.is_empty = false;
    out_result.has_overflow = false;
    out_result.bytes_read = 0;

    if (_fs_manager == nullptr ||
        !_fs_manager->read_file(path, _max_bytes, out_buffer)) {
        return false;
    }
    if (out_buffer.empty()) {
        out_result.is_empty = true;
        return true;
    }
    out_result.bytes_read = out_buffer.size();

    if (detect_binary(out_buffer.data(), out_result.bytes_read)) {
        out_result.is_binary = true;
        return true;
    }
    const char* current = out_buffer.data();
    const char* end =
        out_buffer.data() + out_result.bytes_read;

    while (current < end &&
           out_result.lines.size() < _max_lines) {
        const std::size_t remaining =
            static_cast<std::size_t>(end - current);
        const void* next_newline =
            std::memchr(current, '\n', remaining);

        if (next_newline != nullptr) {
            const char* newline =
                static_cast<const char*>(next_newline);
            std::size_t line_length =
                static_cast<std::size_t>(newline - current);
            if (line_length > 0 &&
                current[line_length - 1] == '\r') {
                --line_length;
            }
            out_result.lines.emplace_back(
                current,
                line_length
            );
            current = newline + 1;
        } else {
            std::size_t line_length = remaining;
            if (line_length > 0 &&
                current[line_length - 1] == '\r') {
                --line_length;
            }
            out_result.lines.emplace_back(
                current,
                line_length
            );
            break;
        }
    }

    if (current < end) {
        out_result.has_overflow = true;
    }

    return true;
}

bool FilePreviewer::read_entire_file(
    const std::filesystem::path& path,
    std::vector<char>& out_buffer,
    PreviewResult& out_result
) {
    out_result.lines.clear();
    out_result.is_binary = false;
    out_result.is_empty = false;
    out_result.has_overflow = false;
    out_result.bytes_read = 0;

    if (_fs_manager == nullptr ||
        !_fs_manager->read_file(path, out_buffer)) {
        return false;
    }

    out_result.bytes_read = out_buffer.size();
    if (out_buffer.empty()) {
        out_result.is_empty = true;
        return true;
    }

    const char* data_ptr = out_buffer.data();
    if (detect_binary(data_ptr, out_buffer.size())) {
        out_result.is_binary = true;
        return true;
    }

    const char* current = data_ptr;
    const char* end = data_ptr + out_buffer.size();
    while (current < end) {
        const std::size_t remaining =
            static_cast<std::size_t>(end - current);
        const void* next_newline =
            std::memchr(current, '\n', remaining);

        if (next_newline != nullptr) {
            const char* newline =
                static_cast<const char*>(next_newline);
            std::size_t line_length =
                static_cast<std::size_t>(newline - current);
            if (line_length > 0 &&
                current[line_length - 1] == '\r') {
                --line_length;
            }
            out_result.lines.emplace_back(
                current,
                line_length
            );
            current = newline + 1;
        } else {
            std::size_t line_length = remaining;
            if (line_length > 0 &&
                current[line_length - 1] == '\r') {
                --line_length;
            }
            out_result.lines.emplace_back(
                current,
                line_length
            );
            break;
        }
    }

    return true;
}

} // namespace arex
