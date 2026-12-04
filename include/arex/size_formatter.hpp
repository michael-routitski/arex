#ifndef AREX_SIZE_FORMATTER_HPP
#define AREX_SIZE_FORMATTER_HPP

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace arex {

inline constexpr std::size_t formatted_size_capacity = 9;
inline constexpr int size_unit_shift_bits = 10;
inline constexpr int size_kib_shift = 10;
inline constexpr int size_mib_shift = 20;
inline constexpr int size_gib_shift = 30;
inline constexpr int size_tib_shift = 40;
inline constexpr std::uint64_t size_unit_scale = 1024ULL;
inline constexpr std::uint64_t size_tenths_mask = 1023ULL;
inline constexpr std::uint64_t size_tenths_scale = 10ULL;
inline constexpr std::size_t size_byte_field_width = 6;
inline constexpr std::size_t size_unit_field_width = 4;
inline constexpr std::size_t size_unit_suffix_width = 3;
inline constexpr std::size_t size_digit_buffer_capacity = 20;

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
