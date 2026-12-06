#include <arex/settings.hpp>

#include <array>
#include <string_view>

namespace arex {

Settings::Settings() {
    static constexpr std::array<std::string_view, 24>
        extensions{
            ".c", ".h", ".hpp", ".cpp", ".cc", ".cxx",
            ".cs", ".java", ".kt", ".kts", ".js", ".jsx",
            ".m", ".mm", ".ts", ".tsx", ".py", ".rb",
            ".php", ".go", ".rs", ".swift", ".sh", ".bash"
        };
    for (const std::string_view suffix : extensions) {
        if (_loc_extension_count >= _loc_extensions.size()) {
            break;
        }
        _loc_extensions[_loc_extension_count] = LocExtension{
            .suffix = suffix,
            .suffix_length = suffix.size()
        };
        ++_loc_extension_count;
    }
}

std::span<const LocExtension>
Settings::loc_extensions() const noexcept {
    return std::span<const LocExtension>(
        _loc_extensions.data(),
        _loc_extension_count
    );
}

bool Settings::matches_loc_extension(
    std::string_view name
) const noexcept {
    for (const LocExtension& extension :
         loc_extensions()) {
        if (name.size() >= extension.suffix_length &&
            name.compare(
                name.size() - extension.suffix_length,
                extension.suffix_length,
                extension.suffix
            ) == 0) {
            return true;
        }
    }
    return false;
}

bool Settings::loc_scan_include_comments_check() const noexcept {
    return _loc_scan_include_comments_check;
}

void Settings::set_loc_scan_include_comments_check(
    bool enabled
) noexcept {
    _loc_scan_include_comments_check = enabled;
}

Settings& settings() noexcept {
    static Settings instance;
    return instance;
}

} // namespace arex
