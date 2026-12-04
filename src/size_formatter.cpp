#include <arex/size_formatter.hpp>

#include <charconv>
#include <system_error>

namespace arex {

namespace {

void append_right_aligned(
    std::array<char, formatted_size_capacity>& output,
    std::size_t& length,
    std::uint64_t value,
    std::size_t width
) noexcept {
    char digits[
        size_digit_buffer_capacity
    ]{};
    char* digits_end =
        digits + sizeof(digits);
    const auto result =
        std::to_chars(
            digits,
            digits_end,
            value
        );
    if (result.ec != std::errc{}) {
        return;
    }

    const std::size_t digit_count =
        static_cast<std::size_t>(
            result.ptr - digits
        );
    const std::size_t leading =
        digit_count < width
            ? width - digit_count
            : 0;
    for (std::size_t i = 0;
         i < leading &&
             length < output.size();
         ++i) {
        output[length++] = ' ';
    }
    for (std::size_t i = 0;
         i < digit_count &&
             length < output.size();
         ++i) {
        output[length++] = digits[i];
    }
}

} // namespace

std::string format_size(std::uint64_t bytes) {
    const FormattedSize result =
        format_size_fixed(bytes);
    return std::string(
        result.text.data(),
        result.length
    );
}

FormattedSize format_size_fixed(
    std::uint64_t bytes
) noexcept {
    FormattedSize result{};
    if (bytes <
        (std::uint64_t{1} << size_kib_shift)) {
        std::size_t length = 0;
        append_right_aligned(
            result.text,
            length,
            bytes,
            size_byte_field_width
        );
        if (length + size_unit_suffix_width
            <= result.text.size()) {
            result.text[length++] = ' ';
            result.text[length++] = 'B';
            result.text[length++] = ' ';
        }
        result.length = length;
        return result;
    }

    int shift = size_kib_shift;
    std::string_view unit = "KB";
    if (bytes >=
        (std::uint64_t{1} << size_tib_shift)) {
        shift = size_tib_shift;
        unit = "TB";
    } else if (bytes >=
               (std::uint64_t{1} << size_gib_shift)) {
        shift = size_gib_shift;
        unit = "GB";
    } else if (bytes >=
               (std::uint64_t{1} << size_mib_shift)) {
        shift = size_mib_shift;
        unit = "MB";
    }

    const std::uint64_t whole =
        bytes >> shift;
    const std::uint64_t tenths =
        (((bytes >> (shift - size_unit_shift_bits)) &
          size_tenths_mask) *
         size_tenths_scale) >>
        size_unit_shift_bits;

    std::size_t length = 0;
    append_right_aligned(
        result.text,
        length,
        whole,
        size_unit_field_width
    );
    if (length < result.text.size()) {
        result.text[length++] = '.';
    }
    if (length < result.text.size()) {
        result.text[length++] =
            static_cast<char>('0' + tenths);
    }
    if (length < result.text.size()) {
        result.text[length++] = ' ';
    }
    for (char ch : unit) {
        if (length >= result.text.size()) {
            break;
        }
        result.text[length++] = ch;
    }
    result.length = length;
    return result;
}

} // namespace arex
