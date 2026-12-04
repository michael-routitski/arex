#include <arex/directory_scanner.hpp>

#include <algorithm>
#include <array>
#include <ctime>
#include <cstddef>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <linux/stat.h>
#include <string_view>
#include <sys/stat.h>
#include <sys/types.h>
#include <utility>

namespace arex {

namespace {

std::size_t utf8_character_count(
    std::string_view text
) noexcept {
    std::size_t characters = 0;
    std::size_t offset = 0;
    while (offset < text.size()) {
        const unsigned char first =
            static_cast<unsigned char>(text[offset]);
        std::size_t sequence_size = 1;
        if ((first & 0xF8U) == 0xF0U) {
            sequence_size =
                terminal_constants::UTF8_FOUR_BYTE_SEQUENCE;
        } else if ((first & 0xF0U) == 0xE0U) {
            sequence_size =
                terminal_constants::UTF8_THREE_BYTE_SEQUENCE;
        } else if ((first & 0xE0U) == 0xC0U) {
            sequence_size =
                terminal_constants::UTF8_TWO_BYTE_SEQUENCE;
        }
        offset += std::min(sequence_size, text.size() - offset);
        ++characters;
    }
    return characters;
}

// Fast helper to convert raw d_type to strongly-typed arex::FileType
inline FileType parse_dirent_type(unsigned char d_type) {
    switch (d_type) {
        case DT_REG:  return FileType::Regular;
        case DT_DIR:  return FileType::Directory;
        case DT_LNK:  return FileType::Symlink;
        case DT_UNKNOWN: return FileType::Unknown;
        default:      return FileType::Other;
    }
}

// Fallback resolver for filesystems where d_type is DT_UNKNOWN (e.g., some NFS/XFS mounts)
inline FileType resolve_stat_fallback(const char* base_path, const char* name) {
    char full_path[
        directory_scanner_fallback_path_capacity
    ];
    std::snprintf(full_path, sizeof(full_path), "%s/%s", base_path, name);

    struct stat statbuf{};
    if (::lstat(full_path, &statbuf) == 0) {
        if (S_ISDIR(statbuf.st_mode))  return FileType::Directory;
        if (S_ISREG(statbuf.st_mode))  return FileType::Regular;
        if (S_ISLNK(statbuf.st_mode))  return FileType::Symlink;
    }
    return FileType::Other;
}

void format_timestamp(
    std::int64_t seconds,
    std::array<
        char,
        terminal_constants::TIMESTAMP_TEXT_CAPACITY
    >& out
) noexcept {
    out.fill('\0');
    if (seconds <= 0) {
        return;
    }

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
}

void collect_immediate_metadata(
    int directory_fd,
    const char* name,
    DirectoryItem& item
) noexcept {
    item.attributes.fill('\0');
    item.created_text.fill('\0');
    item.modified_text.fill('\0');
    item.file_size = 0;

    struct stat stat_buffer{};
    if (::fstatat(
            directory_fd,
            name,
            &stat_buffer,
            AT_SYMLINK_NOFOLLOW
        ) != 0) {
        return;
    }
    if (S_ISREG(stat_buffer.st_mode) &&
        stat_buffer.st_size >= 0) {
        item.file_size =
            static_cast<std::uintmax_t>(
                stat_buffer.st_size
            );
    }

    char type_character = '?';
    if (S_ISDIR(stat_buffer.st_mode)) {
        type_character = 'd';
    } else if (S_ISREG(stat_buffer.st_mode)) {
        type_character = '-';
    } else if (S_ISLNK(stat_buffer.st_mode)) {
        type_character = 'l';
    } else if (S_ISCHR(stat_buffer.st_mode)) {
        type_character = 'c';
    } else if (S_ISBLK(stat_buffer.st_mode)) {
        type_character = 'b';
    } else if (S_ISFIFO(stat_buffer.st_mode)) {
        type_character = 'p';
    } else if (S_ISSOCK(stat_buffer.st_mode)) {
        type_character = 's';
    }

    item.attributes[
        terminal_constants::ATTRIBUTE_TYPE_INDEX
    ] = type_character;
    item.attributes[
        terminal_constants::ATTRIBUTE_OWNER_READ_INDEX
    ] =
        (stat_buffer.st_mode & S_IRUSR) != 0 ? 'r' : '-';
    item.attributes[
        terminal_constants::ATTRIBUTE_OWNER_WRITE_INDEX
    ] =
        (stat_buffer.st_mode & S_IWUSR) != 0 ? 'w' : '-';
    item.attributes[
        terminal_constants::ATTRIBUTE_OWNER_EXEC_INDEX
    ] =
        (stat_buffer.st_mode & S_IXUSR) != 0 ? 'x' : '-';
    item.attributes[
        terminal_constants::ATTRIBUTE_GROUP_READ_INDEX
    ] =
        (stat_buffer.st_mode & S_IRGRP) != 0 ? 'r' : '-';
    item.attributes[
        terminal_constants::ATTRIBUTE_GROUP_WRITE_INDEX
    ] =
        (stat_buffer.st_mode & S_IWGRP) != 0 ? 'w' : '-';
    item.attributes[
        terminal_constants::ATTRIBUTE_GROUP_EXEC_INDEX
    ] =
        (stat_buffer.st_mode & S_IXGRP) != 0 ? 'x' : '-';
    item.attributes[
        terminal_constants::ATTRIBUTE_OTHER_READ_INDEX
    ] =
        (stat_buffer.st_mode & S_IROTH) != 0 ? 'r' : '-';
    item.attributes[
        terminal_constants::ATTRIBUTE_OTHER_WRITE_INDEX
    ] =
        (stat_buffer.st_mode & S_IWOTH) != 0 ? 'w' : '-';
    item.attributes[
        terminal_constants::ATTRIBUTE_OTHER_EXEC_INDEX
    ] =
        (stat_buffer.st_mode & S_IXOTH) != 0 ? 'x' : '-';
    item.attributes[
        terminal_constants::ATTRIBUTE_TERMINATOR_INDEX
    ] = '\0';

    if ((stat_buffer.st_mode & S_ISUID) != 0) {
        item.attributes[
            terminal_constants::ATTRIBUTE_OWNER_EXEC_INDEX
        ] =
            item.attributes[
                terminal_constants::ATTRIBUTE_OWNER_EXEC_INDEX
            ] == 'x' ? 's' : 'S';
    }
    if ((stat_buffer.st_mode & S_ISGID) != 0) {
        item.attributes[
            terminal_constants::ATTRIBUTE_GROUP_EXEC_INDEX
        ] =
            item.attributes[
                terminal_constants::ATTRIBUTE_GROUP_EXEC_INDEX
            ] == 'x' ? 's' : 'S';
    }
    if ((stat_buffer.st_mode & S_ISVTX) != 0) {
        item.attributes[
            terminal_constants::ATTRIBUTE_OTHER_EXEC_INDEX
        ] =
            item.attributes[
                terminal_constants::ATTRIBUTE_OTHER_EXEC_INDEX
            ] == 'x' ? 't' : 'T';
    }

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
        item.created_text
    );
    format_timestamp(
        static_cast<std::int64_t>(stat_buffer.st_mtime),
        item.modified_text
    );
}

} // namespace

DirectoryScanner::DirectoryScanner(std::size_t initial_item_capacity) {
    (void)initial_item_capacity;
}

bool DirectoryScanner::scan(const std::filesystem::path& path, std::vector<DirectoryItem>& out_items) {
    out_items.clear();

    const std::string path_str = path.string();
    DIR* dir_ptr = ::opendir(path_str.empty() ? "." : path_str.c_str());

    if (!dir_ptr) {
        return false;
    }
    const int directory_fd = ::dirfd(dir_ptr);

    struct dirent* entry = nullptr;
    std::size_t longest_name = 0;

    // do the read directly from kernel buffer without stat calls
    while ((entry = ::readdir(dir_ptr)) != nullptr) {
        const char* name = entry->d_name;

        if (name[0] == '.') {
            if (name[1] == '\0' || (name[1] == '.' && name[2] == '\0')) {
                continue;
            }
        }

        FileType type = parse_dirent_type(entry->d_type);

        // Fallback for filesystems that do not provide d_type in dirent
        if (type == FileType::Unknown) {
            type = resolve_stat_fallback(path_str.c_str(), name);
        }
        if (type == FileType::Regular ||
            type == FileType::Directory) {
            longest_name = std::max(
                longest_name,
                utf8_character_count(name)
            );
        }

        DirectoryItem item{
            .name = std::string(name),
            .type = type
        };
        item.name_width =
            utf8_character_count(item.name);
        collect_immediate_metadata(
            directory_fd,
            name,
            item
        );
        out_items.push_back(std::move(item));
    }

    ::closedir(dir_ptr);

    // Fast inline sort: Directories first (A-Z), then Files (A-Z)
    std::sort(out_items.begin(), out_items.end(), [](const DirectoryItem& a, const DirectoryItem& b) {
        const bool a_is_dir = (a.type == FileType::Directory);
        const bool b_is_dir = (b.type == FileType::Directory);

        if (a_is_dir != b_is_dir) {
            return a_is_dir > b_is_dir; // dirs at the top
        }
        return a.name < b.name;
    });
    for (DirectoryItem& item : out_items) {
        item.longest_name = longest_name;
    }

    return true;
}

} // namespace arex