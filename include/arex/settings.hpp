#ifndef AREX_SETTINGS_HPP
#define AREX_SETTINGS_HPP

#include <array>
#include <cstddef>
#include <span>
#include <string_view>

namespace arex {

struct LocExtension {
    std::string_view suffix;
    std::size_t suffix_length{0};
};

class Settings {
public:
    Settings();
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
