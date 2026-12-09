#include <arex/fs_manager.hpp>

#include <algorithm>
#include <array>
#include <cstring>
#include <string>
#include <string_view>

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
        offset +=
            std::min(sequence_size, text.size() - offset);
        ++characters;
    }
    return characters;
}

bool is_blank(std::string_view line) noexcept {
    for (const char character : line) {
        const unsigned char byte =
            static_cast<unsigned char>(character);
        if (byte != ' ' &&
            byte != '\t' &&
            byte != '\r' &&
            byte != '\n') {
            return false;
        }
    }
    return true;
}

std::string_view trim(std::string_view line) noexcept {
    while (!line.empty()) {
        const char character = line.front();
        if (character != ' ' &&
            character != '\t' &&
            character != '\r' &&
            character != '\n') {
            break;
        }
        line.remove_prefix(1);
    }
    while (!line.empty()) {
        const char character = line.back();
        if (character != ' ' &&
            character != '\t' &&
            character != '\r' &&
            character != '\n') {
            break;
        }
        line.remove_suffix(1);
    }
    return line;
}

bool starts_comment(std::string_view line) noexcept {
    if (line.empty()) {
        return true;
    }
    return line.starts_with("//") ||
        line.starts_with("#") ||
        line.starts_with(";") ||
        line.starts_with("--") ||
        line.starts_with("<!--");
}

bool line_has_code(
    std::string_view trimmed,
    bool& in_block_comment
) noexcept {
    if (in_block_comment) {
        const std::size_t close =
            trimmed.find("*/");
        if (close == std::string_view::npos) {
            return false;
        }
        in_block_comment = false;
        trimmed = trim(trimmed.substr(close + 2));
        if (trimmed.empty()) {
            return false;
        }
    }
    if (starts_comment(trimmed)) {
        return false;
    }

    const std::size_t block_start =
        trimmed.find("/*");
    const std::size_t line_comment =
        trimmed.find("//");
    std::size_t comment_start = trimmed.size();
    if (block_start != std::string_view::npos) {
        comment_start = block_start;
    }
    if (line_comment != std::string_view::npos &&
        line_comment < comment_start) {
        comment_start = line_comment;
    }
    if (comment_start == trimmed.size()) {
        return true;
    }
    if (!trim(trimmed.substr(0, comment_start)).empty()) {
        if (block_start == comment_start) {
            const std::size_t close =
                trimmed.find("*/", block_start + 2);
            if (close == std::string_view::npos) {
                in_block_comment = true;
                return false;
            }
            const std::string_view remainder =
                trim(trimmed.substr(close + 2));
            return !remainder.empty() &&
                !starts_comment(remainder);
        }
        return true;
    }
    if (block_start == comment_start) {
        const std::size_t close =
            trimmed.find("*/", block_start + 2);
        if (close == std::string_view::npos) {
            in_block_comment = true;
            return false;
        }
        const std::string_view remainder =
            trim(trimmed.substr(close + 2));
        return !remainder.empty() &&
            !starts_comment(remainder);
    }
    return false;
}

} // namespace


bool FsManager::exists(
    const std::filesystem::path& path,
    std::error_code& ec
) const {
    return _kernel.exists(path, ec);
}

bool FsManager::is_directory(
    const std::filesystem::path& path,
    std::error_code& ec
) const {
    return _kernel.is_directory(path, ec);
}

bool FsManager::is_regular_file(
    const std::filesystem::path& path,
    std::error_code& ec
) const {
    return _kernel.is_regular_file(path, ec);
}

bool FsManager::enumerate_directory(
    const std::filesystem::path& path,
    std::vector<kernels::FsEntry>& entries
) const {
    return _kernel.enumerate_directory(path, entries);
}

bool FsManager::enumerate_directory_basic(
    const std::filesystem::path& path,
    std::vector<kernels::FsEntry>& entries
) const {
    return _kernel.enumerate_directory_basic(path, entries);
}

bool FsManager::scan_directory(
    const std::filesystem::path& path,
    std::vector<DirectoryItem>& items
) const {
    std::vector<kernels::FsEntry> entries;
    if (!_kernel.enumerate_directory(path, entries)) {
        return false;
    }

    items.clear();
    items.reserve(entries.size());
    std::vector<char> loc_bytes;
    std::size_t longest_name = 0;
    for (const kernels::FsEntry& entry : entries) {
        DirectoryItem item;
        item.name = entry.name;
        item.file_size = entry.size;
        item.loc_count =
            entry.type == kernels::FsEntryType::Regular &&
            settings().matches_loc_extension(entry.name)
                ? count_loc_file(
                      path / entry.name,
                      entry.name,
                      loc_bytes
                  )
                : 0;
        switch (entry.type) {
            case kernels::FsEntryType::Directory:
                item.type = FileType::Directory;
                break;
            case kernels::FsEntryType::Regular:
                item.type = FileType::Regular;
                break;
            case kernels::FsEntryType::Symlink:
                item.type = FileType::Symlink;
                break;
            case kernels::FsEntryType::Unknown:
                item.type = FileType::Unknown;
                break;
            case kernels::FsEntryType::Other:
                item.type = FileType::Other;
                break;
        }
        item.name_width =
            utf8_character_count(item.name);
        if (item.type == FileType::Regular ||
            item.type == FileType::Directory) {
            longest_name =
                std::max(longest_name, item.name_width);
        }
        item.attributes = entry.attributes;
        item.created_text = entry.created_text;
        item.modified_text = entry.modified_text;
        items.push_back(std::move(item));
    }

    std::sort(
        items.begin(),
        items.end(),
        [](const DirectoryItem& left,
           const DirectoryItem& right) {
            const bool left_directory =
                left.type == FileType::Directory;
            const bool right_directory =
                right.type == FileType::Directory;
            if (left_directory != right_directory) {
                return left_directory >
                    right_directory;
            }
            return left.name < right.name;
        }
    );
    for (DirectoryItem& item : items) {
        item.longest_name = longest_name;
    }
    return true;
}

bool FsManager::is_valid_name(
    std::string_view name
) noexcept {
    if (name.empty() ||
        name == "." ||
        name == "..") {
        return false;
    }
    if (name.find_first_of("/\\<>:\"|?*") !=
        std::string_view::npos) {
        return false;
    }
    for (const char character : name) {
        if (static_cast<unsigned char>(character) < 32) {
            return false;
        }
    }
    return true;
}

bool FsManager::is_protected_path(
    const std::filesystem::path& path
) const {
    std::error_code ec;
    std::filesystem::path absolute =
        _kernel.weakly_canonical(path, ec);
    if (ec) {
        absolute = path.lexically_normal();
    }
    if (!absolute.is_absolute()) {
        absolute =
            _kernel.absolute(absolute, ec).lexically_normal();
        if (ec) {
            return false;
        }
    }
    absolute = absolute.lexically_normal();
    const std::filesystem::path root =
        absolute.root_path();
    if (absolute == root) {
        return true;
    }
    if (absolute.parent_path() == root) {
        return _kernel.is_directory(absolute, ec) && !ec;
    }
    return false;
}

bool FsManager::create_file(
    const std::filesystem::path& path,
    std::error_code& ec
) const {
    return _kernel.create_file(path, ec);
}

bool FsManager::create_directory(
    const std::filesystem::path& path,
    std::error_code& ec
) const {
    return _kernel.create_directory(path, ec);
}

bool FsManager::remove_file(
    const std::filesystem::path& path,
    std::error_code& ec
) const {
    return _kernel.remove_file(path, ec);
}

std::uintmax_t FsManager::remove_all(
    const std::filesystem::path& path,
    std::error_code& ec
) const {
    return _kernel.remove_all(path, ec);
}

bool FsManager::move(
    const std::filesystem::path& source,
    const std::filesystem::path& destination,
    std::error_code& ec
) const {
    return _kernel.rename(source, destination, ec);
}

bool FsManager::copy(
    const std::filesystem::path& source,
    const std::filesystem::path& destination,
    bool recursive,
    std::error_code& ec
) const {
    return _kernel.copy(
        source,
        destination,
        recursive,
        true,
        ec
    );
}

bool FsManager::copy_to_clipboard(
    const std::string& text
) const {
    return _kernel.copy_to_clipboard(text);
}

bool FsManager::read_file(
    const std::filesystem::path& path,
    std::vector<char>& bytes
) const {
    return _kernel.read_file(path, bytes);
}

bool FsManager::read_file(
    const std::filesystem::path& path,
    std::size_t max_bytes,
    std::vector<char>& bytes
) const {
    return _kernel.read_file(path, max_bytes, bytes);
}

std::uint64_t FsManager::count_loc_file(
    const std::filesystem::path& path,
    std::string_view name
) const {
    std::vector<char> bytes;
    return count_loc_file(path, name, bytes);
}

std::uint64_t FsManager::count_loc_file(
    const std::filesystem::path& path,
    std::string_view name,
    std::vector<char>& bytes
) const {
    if (!settings().matches_loc_extension(name)) {
        return 0;
    }
    if (!_kernel.read_file(path, bytes)) {
        return 0;
    }
    if (bytes.empty()) {
        return 0;
    }
    if (std::memchr(
            bytes.data(),
            '\0',
            bytes.size()
        ) != nullptr) {
        return 0;
    }
    std::uint64_t loc_count = 0;
    bool in_block_comment = false;
    std::size_t line_start = 0;
    for (std::size_t index = 0;
         index <= bytes.size();
         ++index) {
        if (index < bytes.size() &&
            bytes[index] != '\n') {
            continue;
        }
        std::string_view line(
            bytes.data() + line_start,
            index - line_start
        );
        line_start = index + 1;
        if (!is_blank(line)) {
            if (!settings().loc_scan_include_comments_check()) {
                ++loc_count;
            } else {
                std::string_view trimmed = trim(line);
                if (line_has_code(trimmed, in_block_comment)) {
                    ++loc_count;
                }
            }
        }
    }
    return loc_count;
}

std::filesystem::path FsManager::current_path(
    std::error_code& ec
) const {
    return _kernel.current_path(ec);
}

std::filesystem::path FsManager::canonical(
    const std::filesystem::path& path,
    std::error_code& ec
) const {
    return _kernel.canonical(path, ec);
}

std::filesystem::path FsManager::relative(
    const std::filesystem::path& path,
    const std::filesystem::path& base,
    std::error_code& ec
) const {
    return _kernel.relative(path, base, ec);
}

} // namespace arex
