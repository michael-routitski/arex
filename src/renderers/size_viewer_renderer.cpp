#include <arex/renderers/size_viewer_renderer.hpp>

#include <arex/size_formatter.hpp>
#include <arex/terminal_line_buffer.hpp>

#include <algorithm>
#include <charconv>
#include <cstring>
#include <string_view>
#include <system_error>

namespace arex {

namespace {

kernels::TerminalBackground rank_background(
    SizeViewerRank rank
) noexcept {
    switch (rank) {
        case SizeViewerRank::Highest:
            return kernels::TerminalBackground::DarkRed;
        case SizeViewerRank::Second:
            return kernels::TerminalBackground::Orange;
        case SizeViewerRank::Normal:
            break;
    }
    return kernels::TerminalBackground::DarkBlue;
}

void append_segment(
    kernels::TerminalLine& line,
    std::string_view text,
    kernels::TerminalStyle style,
    kernels::TerminalBackground background
) noexcept {
    if (text.empty() ||
        line.segment_count >= line.segments.size()) {
        return;
    }
    line.segments[line.segment_count++] =
        kernels::TerminalTextSegment{
            .text = text,
            .style = style,
            .foreground =
                kernels::TerminalForeground::Default,
            .repeat_count = 1,
            .background = background
        };
}

std::size_t append_loc_text(
    char* output,
    std::size_t output_size,
    std::uint64_t value
) noexcept {
    char digits[
        terminal_constants::METADATA_DIGITS_CAPACITY
    ]{};
    const std::to_chars_result result =
        std::to_chars(
            digits,
            digits + sizeof(digits),
            value
        );
    if (result.ec != std::errc{}) {
        return 0;
    }
    const std::size_t length =
        static_cast<std::size_t>(result.ptr - digits);
    const std::size_t copy_size =
        std::min(length, output_size);
    std::memcpy(output, digits, copy_size);
    return copy_size;
}

} // namespace

void SizeViewerRenderer::render(
    kernels::TerminalLine& line,
    std::uint64_t value,
    std::uint8_t percentage,
    SizeViewerRank rank,
    SizeViewerMetric metric,
    bool waiting,
    kernels::TerminalStyle style
) noexcept {
    std::array<char, terminal_constants::SIZE_VIEWER_INNER_WIDTH>
        widget{};
    widget.fill(' ');

    char text[
        terminal_constants::RENDER_TEXT_BUFFER_CAPACITY
    ]{};
    std::size_t text_length = 0;
    text[text_length++] = ' ';

    if (waiting) {
        text[text_length++] = '.';
        text[text_length++] = '.';
        text[text_length++] = '.';
    } else if (metric == SizeViewerMetric::Size) {
        const FormattedSize formatted =
            format_size_fixed(value);
        std::string_view actual(
            formatted.text.data(),
            formatted.length
        );
        while (!actual.empty() &&
               actual.front() == ' ') {
            actual.remove_prefix(1);
        }
        while (!actual.empty() &&
               actual.back() == ' ') {
            actual.remove_suffix(1);
        }
        const std::size_t copy_size =
            std::min(actual.size(), sizeof(text) - text_length);
        std::memcpy(
            text + text_length,
            actual.data(),
            copy_size
        );
        text_length += copy_size;
    } else {
        const std::size_t loc_length = append_loc_text(
            text + text_length,
            sizeof(text) - text_length,
            value
        );
        text_length += loc_length;
    }

    if (text_length == 0) {
        text_length = 1;
        text[0] = ' ';
    }

    const std::size_t displayed_length =
        std::min(text_length,
                 terminal_constants::SIZE_VIEWER_INNER_WIDTH);
    std::memcpy(
        widget.data(),
        text,
        std::min(
            displayed_length,
            terminal_constants::SIZE_VIEWER_INNER_WIDTH
        )
    );

    const std::size_t filled =
        waiting
            ? std::size_t{0}
            : (static_cast<std::size_t>(percentage) *
               terminal_constants::SIZE_VIEWER_INNER_WIDTH +
               50) /
                100;
    const std::size_t filled_count =
        std::min(
            filled,
            terminal_constants::SIZE_VIEWER_INNER_WIDTH
        );

    constexpr std::size_t viewer_slot_count =
        TerminalLineBuffer::capacity_value * 2;
    thread_local std::array<
        std::array<
            char,
            terminal_constants::SIZE_VIEWER_INNER_WIDTH
        >,
        viewer_slot_count
    > backing_slots{};
    thread_local std::size_t backing_slot = 0;
    std::array<
        char,
        terminal_constants::SIZE_VIEWER_INNER_WIDTH
    >& backing =
        backing_slots[backing_slot];
    backing_slot =
        (backing_slot + 1) %
        backing_slots.size();
    backing = widget;

    append_segment(
        line,
        " [",
        style,
        kernels::TerminalBackground::Default
    );
    if (filled_count > 0) {
        append_segment(
            line,
            std::string_view(
                backing.data(),
                filled_count
            ),
            style,
            rank_background(rank)
        );
    }
    append_segment(
        line,
        std::string_view(
            backing.data() + filled_count,
            terminal_constants::SIZE_VIEWER_INNER_WIDTH -
                filled_count
        ),
        style,
        kernels::TerminalBackground::Default
    );
    append_segment(
        line,
        "] ",
        style,
        kernels::TerminalBackground::Default
    );
}

} // namespace arex
