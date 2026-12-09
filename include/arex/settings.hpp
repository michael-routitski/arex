#ifndef AREX_SETTINGS_HPP
#define AREX_SETTINGS_HPP

#include <array>
#include <cstddef>
#include <span>
#include <string_view>
#include <string>
#include <vector>

namespace arex {

struct LocExtension {
    std::string_view suffix;
    std::size_t suffix_length{0};
};

struct EditorCandidate {
    std::string_view display_name;
    std::string_view executable;
    std::string_view help_argument;
};

struct AvailableEditor {
    std::string display_name;
    std::string executable;
};

inline constexpr std::array<
    EditorCandidate,
    7
> linux_editor_candidates{
    EditorCandidate{
        .display_name = "Vim",
        .executable = "vim",
        .help_argument = "--help"
    },
    EditorCandidate{
        .display_name = "Neovim",
        .executable = "nvim",
        .help_argument = "--help"
    },
    EditorCandidate{
        .display_name = "Nano",
        .executable = "nano",
        .help_argument = "--help"
    },
    EditorCandidate{
        .display_name = "Micro",
        .executable = "micro",
        .help_argument = "--help"
    },
    EditorCandidate{
        .display_name = "Emacs",
        .executable = "emacs",
        .help_argument = "--help"
    },
    EditorCandidate{
        .display_name = "Vi",
        .executable = "vi",
        .help_argument = "--help"
    },
    EditorCandidate{
        .display_name = "Helix",
        .executable = "hx",
        .help_argument = "--help"
    }
};

inline constexpr std::array<
    EditorCandidate,
    3
> windows_editor_candidates{
    EditorCandidate{
        .display_name = "Notepad",
        .executable = "notepad.exe",
        .help_argument = "/?"
    },
    EditorCandidate{
        .display_name = "Notepad++",
        .executable = "notepad++.exe",
        .help_argument = "--help"
    },
    EditorCandidate{
        .display_name = "Micro",
        .executable = "micro.exe",
        .help_argument = "--help"
    }
};

class Settings {
public:
    Settings();
    std::vector<AvailableEditor> available_editors;
    [[nodiscard]] std::span<const LocExtension>
    loc_extensions() const noexcept;
    [[nodiscard]] bool loc_scan_include_comments_check() const noexcept;
    void set_loc_scan_include_comments_check(bool enabled) noexcept;
    [[nodiscard]] bool matches_loc_extension(
        std::string_view name
    ) const noexcept;

private:
    static constexpr std::size_t loc_extension_capacity = 32;
    std::array<
        LocExtension,
        loc_extension_capacity
    > _loc_extensions{};
    std::size_t _loc_extension_count{0};
    bool _loc_scan_include_comments_check{false};
};

[[nodiscard]] Settings& settings() noexcept;

} // namespace arex

#endif // AREX_SETTINGS_HPP
