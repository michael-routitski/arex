#ifndef AREX_OPTIONS_STATE_HPP
#define AREX_OPTIONS_STATE_HPP

#include <cstddef>
#include <cstdint>

namespace arex {

enum class OptionIndex : std::uint8_t {
    Size = 0,
    DirDepth,
    DirCount,
    Attributes,
    Created,
    Modified,
    Preview
};

struct OptionsState {
    static constexpr std::size_t count_value = 7;
    static constexpr std::uint64_t default_bits = 0x7FU;

    std::uint64_t bits{default_bits};

    [[nodiscard]] static constexpr std::size_t count() noexcept {
        return count_value;
    }

    [[nodiscard]] constexpr bool is_enabled(
        OptionIndex index
    ) const noexcept {
        const std::size_t position =
            static_cast<std::size_t>(index);
        return position < count_value &&
            (bits & (std::uint64_t{1} << position)) != 0;
    }

    [[nodiscard]] constexpr bool is_enabled(
        std::size_t position
    ) const noexcept {
        return position < count_value &&
            (bits & (std::uint64_t{1} << position)) != 0;
    }

    constexpr void set(
        OptionIndex index,
        bool enabled
    ) noexcept {
        set(static_cast<std::size_t>(index), enabled);
    }

    constexpr void set(
        std::size_t position,
        bool enabled
    ) noexcept {
        if (position >= count_value) {
            return;
        }
        const std::uint64_t mask =
            std::uint64_t{1} << position;
        if (enabled) {
            bits |= mask;
        } else {
            bits &= ~mask;
        }
    }

    constexpr void toggle(OptionIndex index) noexcept {
        toggle(static_cast<std::size_t>(index));
    }

    constexpr void toggle(std::size_t position) noexcept {
        if (position < count_value) {
            bits ^= std::uint64_t{1} << position;
        }
    }

    [[nodiscard]] constexpr std::size_t name_column_start() const noexcept {
        constexpr std::size_t prefix_and_label_width = 10;
        std::size_t start = prefix_and_label_width;
        if (is_enabled(OptionIndex::Attributes)) {
            start += 12;
        }
        if (is_enabled(OptionIndex::Created)) {
            start += 18;
        }
        if (is_enabled(OptionIndex::Modified)) {
            start += 18;
        }
        return start;
    }
};

static_assert(
    sizeof(OptionsState) == sizeof(std::uint64_t),
    "OptionsState must remain a 64-bit packed value"
);

} // namespace arex

#endif // AREX_OPTIONS_STATE_HPP
