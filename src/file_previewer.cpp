#include <arex/file_previewer.hpp>

#include <algorithm>
#include <cstring>
#include <fcntl.h>
#include <fstream>
#include <iterator>

#if defined(_WIN32)
    #include <io.h>
    #include <windows.h>
#else
    #include <sys/mman.h>
    #include <sys/stat.h>
    #include <unistd.h>
#endif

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

FilePreviewer::FilePreviewer(std::size_t max_lines, std::size_t max_bytes)
    : _max_lines(max_lines), _max_bytes(max_bytes) {}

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

#if defined(_WIN32)
    const HANDLE hFile = CreateFileW(
        path.c_str(),
        GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    if (hFile == INVALID_HANDLE_VALUE) {
        return false;
    }

    out_buffer.resize(_max_bytes);
    DWORD bytesRead = 0;
    const BOOL success = ReadFile(
        hFile,
        out_buffer.data(),
        static_cast<DWORD>(_max_bytes),
        &bytesRead,
        NULL
    );
    CloseHandle(hFile);

    if (!success || bytesRead == 0) {
        out_result.is_empty = true;
        return true;
    }

    const std::size_t file_size = static_cast<std::size_t>(bytesRead);
    const char* mapped_data = out_buffer.data();
#else
    const int fd = ::open(path.c_str(), O_RDONLY);
    if (fd == -1) {
        return false;
    }

    struct stat st{};
    if (::fstat(fd, &st) == -1 || st.st_size == 0) {
        ::close(fd);
        out_result.is_empty = true;
        return true;
    }

    const std::size_t file_size =
        static_cast<std::size_t>(st.st_size);
    const std::size_t map_size =
        std::min(file_size, _max_bytes);

    void* map_ptr =
        ::mmap(nullptr, map_size, PROT_READ, MAP_PRIVATE, fd, 0);
    ::close(fd);

    if (map_ptr == MAP_FAILED) {
        return false;
    }

    const char* mapped_data =
        static_cast<const char*>(map_ptr);
#endif

    out_result.bytes_read = std::min(file_size, _max_bytes);

    if (detect_binary(mapped_data, out_result.bytes_read)) {
        out_result.is_binary = true;
#if !defined(_WIN32)
        ::munmap(map_ptr, map_size);
#endif
        return true;
    }

#if !defined(_WIN32)
    out_buffer.assign(
        mapped_data,
        mapped_data + out_result.bytes_read
    );
    ::munmap(map_ptr, map_size);
    const char* data_ptr = out_buffer.data();
#else
    const char* data_ptr = mapped_data;
#endif

    const char* current = data_ptr;
    const char* end =
        data_ptr + out_result.bytes_read;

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

    std::ifstream input(path, std::ios::binary);
    if (!input) {
        return false;
    }

    out_buffer.assign(
        std::istreambuf_iterator<char>(input),
        std::istreambuf_iterator<char>()
    );
    if (input.bad()) {
        out_buffer.clear();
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
