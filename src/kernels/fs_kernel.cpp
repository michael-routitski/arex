#include <arex/kernels/fs_kernel.hpp>

#include <algorithm>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <limits>
#include <string>

#if defined(_WIN32)
#include <windows.h>
#else
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#if defined(__linux__)
#include <linux/stat.h>
#endif
#endif

namespace arex::kernels {

namespace {

void format_timestamp(
    std::int64_t seconds,
    std::array<char, fs_timestamp_text_capacity>& out
) noexcept;

bool enumerate_directory_impl(
    const std::filesystem::path& path,
    std::vector<FsEntry>& entries,
    bool include_display_metadata
) {
    entries.clear();
#if defined(_WIN32)
    (void)include_display_metadata;
    std::error_code ec;
    std::filesystem::directory_iterator iterator(
        path,
        ec
    );
    if (ec) {
        return false;
    }
    for (; iterator != std::filesystem::directory_iterator{};
         iterator.increment(ec)) {
        if (ec) {
            ec.clear();
            continue;
        }
        const std::string name =
            iterator->path().filename().string();
        if (name.empty() || name == "." || name == "..") {
            continue;
        }
        FsEntry fs_entry;
        fs_entry.name = name;
        const std::filesystem::file_status status =
            iterator->symlink_status(ec);
        if (ec) {
            ec.clear();
            fs_entry.type = FsEntryType::Unknown;
        } else if (std::filesystem::is_symlink(status)) {
            fs_entry.type = FsEntryType::Symlink;
        } else if (std::filesystem::is_directory(status)) {
            fs_entry.type = FsEntryType::Directory;
        } else if (std::filesystem::is_regular_file(status)) {
            fs_entry.type = FsEntryType::Regular;
            fs_entry.size = iterator->file_size(ec);
            if (ec) {
                fs_entry.size = 0;
                ec.clear();
            }
        } else {
            fs_entry.type = FsEntryType::Other;
        }
        entries.push_back(std::move(fs_entry));
    }
    return true;
#else
    const std::string path_string =
        path.string().empty() ? "." : path.string();
    DIR* directory =
        ::opendir(path_string.c_str());
    if (directory == nullptr) {
        return false;
    }
    const int directory_fd = ::dirfd(directory);
    struct dirent* entry = nullptr;
    while ((entry = ::readdir(directory)) != nullptr) {
        const char* name = entry->d_name;
        if (name[0] == '.' &&
            (name[1] == '\0' ||
             (name[1] == '.' && name[2] == '\0'))) {
            continue;
        }

        FsEntry fs_entry;
        fs_entry.name = name;

        struct stat stat_buffer{};
        if (::fstatat(
                directory_fd,
                name,
                &stat_buffer,
                AT_SYMLINK_NOFOLLOW
            ) != 0) {
            fs_entry.type = FsEntryType::Unknown;
            entries.push_back(std::move(fs_entry));
            continue;
        }
        fs_entry.device =
            static_cast<std::uint64_t>(stat_buffer.st_dev);
        if (S_ISLNK(stat_buffer.st_mode)) {
            fs_entry.type = FsEntryType::Symlink;
        } else if (S_ISDIR(stat_buffer.st_mode)) {
            fs_entry.type = FsEntryType::Directory;
        } else if (S_ISREG(stat_buffer.st_mode)) {
            fs_entry.type = FsEntryType::Regular;
            fs_entry.size =
                stat_buffer.st_size >= 0
                    ? static_cast<std::uintmax_t>(
                          stat_buffer.st_size
                      )
                    : std::uintmax_t{0};
        } else {
            fs_entry.type = FsEntryType::Other;
        }

        if (include_display_metadata) {
            char type_character = '-';
            if (S_ISDIR(stat_buffer.st_mode)) type_character = 'd';
            else if (S_ISLNK(stat_buffer.st_mode)) type_character = 'l';
            else if (S_ISCHR(stat_buffer.st_mode)) type_character = 'c';
            else if (S_ISBLK(stat_buffer.st_mode)) type_character = 'b';
            else if (S_ISFIFO(stat_buffer.st_mode)) type_character = 'p';
            else if (S_ISSOCK(stat_buffer.st_mode)) type_character = 's';
            fs_entry.attributes[0] = type_character;
            fs_entry.attributes[1] =
                (stat_buffer.st_mode & S_IRUSR) != 0 ? 'r' : '-';
            fs_entry.attributes[2] =
                (stat_buffer.st_mode & S_IWUSR) != 0 ? 'w' : '-';
            fs_entry.attributes[3] =
                (stat_buffer.st_mode & S_IXUSR) != 0 ? 'x' : '-';
            fs_entry.attributes[4] =
                (stat_buffer.st_mode & S_IRGRP) != 0 ? 'r' : '-';
            fs_entry.attributes[5] =
                (stat_buffer.st_mode & S_IWGRP) != 0 ? 'w' : '-';
            fs_entry.attributes[6] =
                (stat_buffer.st_mode & S_IXGRP) != 0 ? 'x' : '-';
            fs_entry.attributes[7] =
                (stat_buffer.st_mode & S_IROTH) != 0 ? 'r' : '-';
            fs_entry.attributes[8] =
                (stat_buffer.st_mode & S_IWOTH) != 0 ? 'w' : '-';
            fs_entry.attributes[9] =
                (stat_buffer.st_mode & S_IXOTH) != 0 ? 'x' : '-';
            fs_entry.attributes[10] = '\0';

            std::int64_t created_seconds =
                static_cast<std::int64_t>(stat_buffer.st_ctime);
#if defined(__linux__)
            struct statx statx_buffer{};
            if (::statx(
                    directory_fd,
                    name,
                    AT_SYMLINK_NOFOLLOW,
                    STATX_BTIME,
                    &statx_buffer
                ) == 0 &&
                (statx_buffer.stx_mask & STATX_BTIME) != 0 &&
                statx_buffer.stx_btime.tv_sec >= 0) {
                created_seconds =
                    static_cast<std::int64_t>(
                        statx_buffer.stx_btime.tv_sec
                    );
            }
#endif
            format_timestamp(
                created_seconds,
                fs_entry.created_text
            );
            format_timestamp(
                static_cast<std::int64_t>(stat_buffer.st_mtime),
                fs_entry.modified_text
            );
        }
        entries.push_back(std::move(fs_entry));
    }
    ::closedir(directory);
    return true;
#endif
}

void format_timestamp(
    std::int64_t seconds,
    std::array<char, fs_timestamp_text_capacity>& out
) noexcept {
    out.fill('\0');
    if (seconds <= 0) {
        return;
    }
#if !defined(_WIN32)
    const std::time_t time_value =
        static_cast<std::time_t>(seconds);
    std::tm local{};
    if (::localtime_r(&time_value, &local) == nullptr) {
        return;
    }
    (void)::strftime(
        out.data(),
        out.size(),
        "%Y-%m-%d %H:%M",
        &local
    );
#else
    (void)seconds;
#endif
}

} // namespace


bool FsKernel::exists(
    const std::filesystem::path& path,
    std::error_code& ec
) const {
    return std::filesystem::exists(path, ec);
}

bool FsKernel::is_directory(
    const std::filesystem::path& path,
    std::error_code& ec
) const {
    return std::filesystem::is_directory(path, ec);
}

bool FsKernel::is_regular_file(
    const std::filesystem::path& path,
    std::error_code& ec
) const {
    return std::filesystem::is_regular_file(path, ec);
}

bool FsKernel::enumerate_directory(
    const std::filesystem::path& path,
    std::vector<FsEntry>& entries
) const {
    return enumerate_directory_impl(path, entries, true);
}

bool FsKernel::enumerate_directory_basic(
    const std::filesystem::path& path,
    std::vector<FsEntry>& entries
) const {
    return enumerate_directory_impl(path, entries, false);
}

bool FsKernel::read_file(
    const std::filesystem::path& path,
    std::vector<char>& bytes
) const {
    return read_file(
        path,
        std::numeric_limits<std::size_t>::max(),
        bytes
    );
}

bool FsKernel::read_file(
    const std::filesystem::path& path,
    std::size_t max_bytes,
    std::vector<char>& bytes
) const {
#if defined(_WIN32)
    HANDLE handle = CreateFileW(
        path.c_str(),
        GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        nullptr,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        nullptr
    );
    if (handle == INVALID_HANDLE_VALUE) {
        bytes.clear();
        return false;
    }
    LARGE_INTEGER file_size{};
    if (!GetFileSizeEx(handle, &file_size) ||
        file_size.QuadPart < 0) {
        CloseHandle(handle);
        bytes.clear();
        return false;
    }
    const std::uint64_t available =
        static_cast<std::uint64_t>(file_size.QuadPart);
    const std::size_t size =
        static_cast<std::size_t>(std::min<std::uint64_t>(
            available,
            max_bytes
        ));
    bytes.resize(size);
    std::size_t offset = 0;
    while (offset < size) {
        const DWORD request_size =
            static_cast<DWORD>(std::min(
                size - offset,
                static_cast<std::size_t>(
                    std::numeric_limits<DWORD>::max()
                )
            ));
        DWORD bytes_read = 0;
        if (!ReadFile(
                handle,
                bytes.data() + offset,
                request_size,
                &bytes_read,
                nullptr
            )) {
            CloseHandle(handle);
            bytes.clear();
            return false;
        }
        if (bytes_read == 0) {
            break;
        }
        offset += static_cast<std::size_t>(bytes_read);
    }
    CloseHandle(handle);
    bytes.resize(offset);
    return true;
#else
    const int fd =
        ::open(path.c_str(), O_RDONLY);
    if (fd < 0) {
        bytes.clear();
        return false;
    }
    struct stat stat_buffer{};
    if (::fstat(fd, &stat_buffer) != 0) {
        ::close(fd);
        bytes.clear();
        return false;
    }
    if (stat_buffer.st_size < 0) {
        ::close(fd);
        bytes.clear();
        return false;
    }
    const std::size_t size =
        std::min(
            max_bytes,
            static_cast<std::uintmax_t>(
                stat_buffer.st_size
            ) >
                std::numeric_limits<std::size_t>::max()
                ? std::numeric_limits<std::size_t>::max()
                : static_cast<std::size_t>(
                      stat_buffer.st_size
                  )
        );
    bytes.resize(size);
    std::size_t offset = 0;
    while (offset < size) {
        const std::size_t request_size =
            std::min(
                size - offset,
                static_cast<std::size_t>(
                    std::numeric_limits<ssize_t>::max()
                )
            );
        const ssize_t bytes_read =
            ::read(
                fd,
                bytes.data() + offset,
                request_size
            );
        if (bytes_read < 0) {
            if (errno == EINTR) {
                continue;
            }
            ::close(fd);
            bytes.clear();
            return false;
        }
        if (bytes_read == 0) {
            break;
        }
        offset += static_cast<std::size_t>(bytes_read);
    }
    ::close(fd);
    bytes.resize(offset);
    return true;
#endif
}

bool FsKernel::create_file(
    const std::filesystem::path& path,
    std::error_code& ec
) const {
    std::ofstream output(path, std::ios::out | std::ios::binary);
    if (!output.is_open()) {
        ec = std::make_error_code(
            std::errc::permission_denied
        );
        return false;
    }
    output.close();
    return !output.fail();
}

bool FsKernel::create_directory(
    const std::filesystem::path& path,
    std::error_code& ec
) const {
    return std::filesystem::create_directory(path, ec);
}

bool FsKernel::remove_file(
    const std::filesystem::path& path,
    std::error_code& ec
) const {
    return std::filesystem::remove(path, ec);
}

std::uintmax_t FsKernel::remove_all(
    const std::filesystem::path& path,
    std::error_code& ec
) const {
    return std::filesystem::remove_all(path, ec);
}

bool FsKernel::rename(
    const std::filesystem::path& source,
    const std::filesystem::path& destination,
    std::error_code& ec
) const {
    std::filesystem::rename(source, destination, ec);
    return !ec;
}

bool FsKernel::copy(
    const std::filesystem::path& source,
    const std::filesystem::path& destination,
    bool recursive,
    bool copy_symlinks,
    std::error_code& ec
) const {
    std::filesystem::copy_options options =
        std::filesystem::copy_options::none;
    if (recursive) {
        options |= std::filesystem::copy_options::recursive;
    }
    if (copy_symlinks) {
        options |= std::filesystem::copy_options::copy_symlinks;
    }
    std::filesystem::copy(source, destination, options, ec);
    return !ec;
}

bool FsKernel::copy_to_clipboard(
    const std::string& text
) const {
#if defined(__APPLE__)
    std::string command =
        "echo -n \"" + text + "\" | pbcopy";
#elif defined(_WIN32)
    std::string command =
        "echo " + text + "| clip";
#else
    std::string command =
        "echo -n \"" + text +
        "\" | xclip -selection clipboard 2>/dev/null";
#endif
    return ::system(command.c_str()) == 0;
}

std::filesystem::path FsKernel::current_path(
    std::error_code& ec
) const {
    return std::filesystem::current_path(ec);
}

std::filesystem::path FsKernel::canonical(
    const std::filesystem::path& path,
    std::error_code& ec
) const {
    return std::filesystem::canonical(path, ec);
}

std::filesystem::path FsKernel::absolute(
    const std::filesystem::path& path,
    std::error_code& ec
) const {
    return std::filesystem::absolute(path, ec);
}

std::filesystem::path FsKernel::weakly_canonical(
    const std::filesystem::path& path,
    std::error_code& ec
) const {
    return std::filesystem::weakly_canonical(path, ec);
}

std::filesystem::path FsKernel::relative(
    const std::filesystem::path& path,
    const std::filesystem::path& base,
    std::error_code& ec
) const {
    return std::filesystem::relative(path, base, ec);
}

} // namespace arex::kernels
