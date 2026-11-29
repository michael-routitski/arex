#include <arex/size_formatter.hpp>

#include <charconv>
#include <format>
#include <system_error>

namespace arex {

namespace {

void append_right_aligned(
    std::array<char, formatted_size_capacity>& output,
    std::size_t& length,
    std::uint64_t value,
    std::size_t width
) noexcept {
    char digits[20]{};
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
    if (bytes < (std::uint64_t{1} << 10)) {
        return std::format("{:6} B ", bytes);
    }

    int shift = 10;
    std::string_view unit = "KB";
    if (bytes >= (std::uint64_t{1} << 40)) {
        shift = 40;
        unit = "TB";
    } else if (bytes >= (std::uint64_t{1} << 30)) {
        shift = 30;
        unit = "GB";
    } else if (bytes >= (std::uint64_t{1} << 20)) {
        shift = 20;
        unit = "MB";
    }

    const std::uint64_t whole =
        bytes >> shift;
    const std::uint64_t tenths =
        (((bytes >> (shift - 10)) & 1023ULL) *
         10ULL) >>
        10;
    return std::format(
        "{:4}.{} {}",
        whole,
        tenths,
        unit
    );
}

FormattedSize format_size_fixed(
    std::uint64_t bytes
) noexcept {
    FormattedSize result{};
    if (bytes < (std::uint64_t{1} << 10)) {
        std::size_t length = 0;
        append_right_aligned(
            result.text,
            length,
            bytes,
            6
        );
        if (length + 3 <= result.text.size()) {
            result.text[length++] = ' ';
            result.text[length++] = 'B';
            result.text[length++] = ' ';
        }
        result.length = length;
        return result;
    }

    int shift = 10;
    std::string_view unit = "KB";
    if (bytes >= (std::uint64_t{1} << 40)) {
        shift = 40;
        unit = "TB";
    } else if (bytes >= (std::uint64_t{1} << 30)) {
        shift = 30;
        unit = "GB";
    } else if (bytes >= (std::uint64_t{1} << 20)) {
        shift = 20;
        unit = "MB";
    }

    const std::uint64_t whole =
        bytes >> shift;
    const std::uint64_t tenths =
        (((bytes >> (shift - 10)) & 1023ULL) *
         10ULL) >>
        10;

    std::size_t length = 0;
    append_right_aligned(
        result.text,
        length,
        whole,
        4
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
