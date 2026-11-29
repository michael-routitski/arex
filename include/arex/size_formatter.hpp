#ifndef AREX_SIZE_FORMATTER_HPP
#define AREX_SIZE_FORMATTER_HPP

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace arex {

inline constexpr std::size_t formatted_size_capacity = 9;

struct FormattedSize {
    std::array<char, formatted_size_capacity> text{};
    std::size_t length{0};
};

[[nodiscard]] std::string format_size(std::uint64_t bytes);

[[nodiscard]] FormattedSize format_size_fixed(
    std::uint64_t bytes
) noexcept;

} // namespace arex

#endif // AREX_SIZE_FORMATTER_HPP
