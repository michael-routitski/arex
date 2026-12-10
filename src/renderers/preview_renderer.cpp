#include <arex/renderers/preview_renderer.hpp>

#include <arex/terminal_constants.hpp>

#include <algorithm>
#include <array>

namespace arex {

namespace {

using TerminalSegment = kernels::TerminalTextSegment;

TerminalSegment make_segment(
    std::string_view text,
    kernels::TerminalStyle style =
        kernels::TerminalStyle::Normal,
    kernels::TerminalForeground foreground =
        kernels::TerminalForeground::Default,
    std::size_t repeat_count = 1,
    kernels::TerminalBackground background =
        kernels::TerminalBackground::Default
) noexcept {
    return TerminalSegment{
        .text = text,
        .style = style,
        .foreground = foreground,
        .repeat_count = repeat_count,
        .background = background
    };
}

void append_segment(
    kernels::TerminalLine& line,
    std::string_view text,
    kernels::TerminalStyle style =
        kernels::TerminalStyle::Normal,
    kernels::TerminalForeground foreground =
        kernels::TerminalForeground::Default,
    std::size_t repeat_count = 1,
    kernels::TerminalBackground background =
        kernels::TerminalBackground::Default
) noexcept {
    if (line.segment_count < line.segments.size()) {
        line.segments[line.segment_count++] =
            make_segment(
                text,
                style,
                foreground,
                repeat_count,
                background
            );
    }
}

std::size_t utf8_sequence_size(
    std::string_view contents,
    std::size_t offset
) noexcept {
    if (offset >= contents.size()) {
        return 0;
    }
    const unsigned char first =
        static_cast<unsigned char>(contents[offset]);
    if ((first & 0x80U) == 0) {
        return 1;
    }
    if ((first & 0xE0U) == 0xC0U) {
        return std::min<std::size_t>(
            terminal_constants::UTF8_TWO_BYTE_SEQUENCE,
            contents.size() - offset
        );
    }
    if ((first & 0xF0U) == 0xE0U) {
        return std::min<std::size_t>(
            terminal_constants::UTF8_THREE_BYTE_SEQUENCE,
            contents.size() - offset
        );
    }
    if ((first & 0xF8U) == 0xF0U) {
        return std::min<std::size_t>(
            terminal_constants::UTF8_FOUR_BYTE_SEQUENCE,
            contents.size() - offset
        );
    }
    return 1;
}

std::size_t tab_expanded_display_width(
    std::string_view contents,
    std::size_t maximum
) noexcept {
    std::size_t bytes = 0;
    std::size_t columns = 0;
    while (bytes < contents.size()) {
        if (contents[bytes] == '\t') {
            const std::size_t tab_width =
                terminal_constants::TAB_STOP_WIDTH -
                (columns %
                 terminal_constants::TAB_STOP_WIDTH);
            columns += tab_width;
            ++bytes;
        } else {
            const std::size_t sequence_size =
                utf8_sequence_size(contents, bytes);
            if (sequence_size == 0) {
                break;
            }
            bytes += sequence_size;
            ++columns;
        }
        if (columns > maximum) {
            return maximum + 1;
        }
    }
    return columns;
}

kernels::TerminalStyle retained_column_style(
    kernels::TerminalStyle fallback,
    std::size_t column,
    std::size_t maximum
) noexcept {
    if (maximum == 1) {
        return kernels::TerminalStyle::Dimmer;
    }
    if (column + terminal_constants::PREVIEW_DIMMER_ROW_OFFSET ==
        maximum) {
        return kernels::TerminalStyle::Dimmer;
    }
    if (column + terminal_constants::PREVIEW_DIM_ROW_OFFSET ==
        maximum) {
        return kernels::TerminalStyle::Dim;
    }
    return fallback;
}

std::size_t append_tab_expanded_text(
    kernels::TerminalLine& line,
    std::string_view contents,
    std::size_t maximum,
    kernels::TerminalStyle fallback_style,
    bool mark_truncated_end
) noexcept {
    std::size_t bytes = 0;
    std::size_t columns = 0;
    std::size_t text_run_start = 0;
    kernels::TerminalStyle text_run_style = fallback_style;
    bool text_run_active = false;

    const auto flush_text_run =
        [&]() noexcept {
            if (!text_run_active ||
                text_run_start >= bytes) {
                text_run_active = false;
                return;
            }
            append_segment(
                line,
                contents.substr(
                    text_run_start,
                    bytes - text_run_start
                ),
                text_run_style
            );
            text_run_active = false;
        };

    while (bytes < contents.size() && columns < maximum) {
        if (contents[bytes] == '\t') {
            if (text_run_active) {
                flush_text_run();
            }
            if (!mark_truncated_end) {
                std::size_t tab_repeat_count = 0;
                while (bytes < contents.size() &&
                       contents[bytes] == '\t' &&
                       columns < maximum) {
                    const std::size_t tab_width =
                        terminal_constants::TAB_STOP_WIDTH -
                        (columns %
                         terminal_constants::TAB_STOP_WIDTH);
                    const std::size_t retained =
                        std::min(
                            tab_width,
                            maximum - columns
                        );
                    tab_repeat_count += retained;
                    columns += retained;
                    ++bytes;
                }
                if (tab_repeat_count > 0) {
                    append_segment(
                        line,
                        " ",
                        fallback_style,
                        kernels::TerminalForeground::Default,
                        tab_repeat_count
                    );
                }
                text_run_start = bytes;
                continue;
            }
            const std::size_t tab_width =
                terminal_constants::TAB_STOP_WIDTH -
                (columns %
                 terminal_constants::TAB_STOP_WIDTH);
            const std::size_t retained =
                std::min(
                    tab_width,
                    maximum - columns
                );
            std::size_t tab_offset = 0;
            while (tab_offset < retained) {
                const kernels::TerminalStyle space_style =
                    mark_truncated_end
                        ? retained_column_style(
                            fallback_style,
                            columns,
                            maximum
                        )
                        : fallback_style;
                std::size_t repeat_count = 1;
                while (tab_offset + repeat_count < retained) {
                    const kernels::TerminalStyle next_style =
                        mark_truncated_end
                            ? retained_column_style(
                                fallback_style,
                                columns + repeat_count,
                                maximum
                            )
                            : fallback_style;
                    if (next_style != space_style) {
                        break;
                    }
                    ++repeat_count;
                }
                append_segment(
                    line,
                    " ",
                    space_style,
                    kernels::TerminalForeground::Default,
                    repeat_count
                );
                columns += repeat_count;
                tab_offset += repeat_count;
            }
            ++bytes;
            text_run_start = bytes;
            continue;
        }

        const std::size_t sequence_size =
            utf8_sequence_size(contents, bytes);
        if (sequence_size == 0) {
            break;
        }
        const kernels::TerminalStyle character_style =
            mark_truncated_end
                ? retained_column_style(
                    fallback_style,
                    columns,
                    maximum
                )
                : fallback_style;
        if (!text_run_active) {
            text_run_start = bytes;
            text_run_style = character_style;
            text_run_active = true;
        } else if (text_run_style != character_style) {
            const std::size_t run_end = bytes;
            append_segment(
                line,
                contents.substr(
                    text_run_start,
                    run_end - text_run_start
                ),
                text_run_style
            );
            text_run_start = bytes;
            text_run_style = character_style;
        }
        bytes += sequence_size;
        ++columns;
    }

    if (text_run_active) {
        append_segment(
            line,
            contents.substr(
                text_run_start,
                bytes - text_run_start
            ),
            text_run_style
        );
    }
    return columns;
}

} // namespace

PreviewLayout PreviewRenderer::calculate_layout(
    kernels::TerminalSize terminal,
    std::size_t fixed_rows
) const noexcept {
    const std::size_t available_height =
        terminal.rows > fixed_rows
            ? terminal.rows - fixed_rows
            : 0;
    return PreviewLayout{
        .terminal = terminal,
        .pane_width = terminal.cols,
        .content_height =
            available_height /
            terminal_constants::PREVIEW_HEIGHT_DIVISOR
    };
}

std::size_t PreviewRenderer::render(
    TerminalLineBuffer& buffer,
    std::span<const std::string> preview_lines,
    bool preview_overflow,
    kernels::TerminalSize terminal,
    std::size_t preview_height
) const noexcept {
    std::size_t rendered_lines = 0;
    const std::size_t preview_width = terminal.cols;
    if (preview_width == 0) {
        return 0;
    }

    kernels::TerminalLine top_separator{
        .segments = {},
        .segment_count = 0,
        .selected = false
    };
    if (preview_width >
        terminal_constants::PREVIEW_TOP_LABEL_WIDTH) {
        append_segment(top_separator, "┌─ Preview ");
        append_segment(
            top_separator,
            "─",
            kernels::TerminalStyle::Normal,
            kernels::TerminalForeground::Default,
            preview_width -
                terminal_constants::PREVIEW_TOP_LABEL_WIDTH -
                1
        );
        append_segment(top_separator, "┐");
    } else {
        append_segment(top_separator, "┌");
        if (preview_width >
            terminal_constants::PREVIEW_BORDER_RESERVED_COLUMNS) {
            append_segment(
                top_separator,
                "─",
                kernels::TerminalStyle::Normal,
                kernels::TerminalForeground::Default,
                preview_width -
                    terminal_constants::PREVIEW_BORDER_RESERVED_COLUMNS
            );
        }
        if (preview_width >
            terminal_constants::PREVIEW_DIMMER_ROW_OFFSET) {
            append_segment(top_separator, "┐");
        }
    }
    if (buffer.append(top_separator)) {
        ++rendered_lines;
    }

    const bool overflow =
        preview_overflow ||
        preview_lines.size() > preview_height;
    for (std::size_t i = 0; i < preview_height; ++i) {
        kernels::TerminalStyle row_style =
            kernels::TerminalStyle::Normal;
        if (overflow) {
            if (i +
                    terminal_constants::PREVIEW_DIM_ROW_OFFSET ==
                preview_height) {
                row_style = kernels::TerminalStyle::Dim;
            } else if (
                i +
                    terminal_constants::PREVIEW_DIMMER_ROW_OFFSET ==
                preview_height
            ) {
                row_style = kernels::TerminalStyle::Dimmer;
            }
        }

        std::string_view content =
            i < preview_lines.size()
                ? preview_lines[i]
                : std::string_view{};
        kernels::TerminalLine line{
            .segments = {},
            .segment_count = 0,
            .selected = false
        };

        append_segment(line, terminal_constants::PREVIEW_PREFIX);
        if (preview_width <=
            terminal_constants::PREVIEW_PREFIX_WIDTH +
                terminal_constants::PREVIEW_BORDER_RESERVED_COLUMNS) {
            const std::size_t remaining =
                preview_width >
                    terminal_constants::PREVIEW_PREFIX_WIDTH
                    ? preview_width -
                        terminal_constants::PREVIEW_PREFIX_WIDTH
                    : 0;
            if (remaining >=
                terminal_constants::PREVIEW_BORDER_RESERVED_COLUMNS) {
                append_segment(line, " ", row_style);
                append_segment(line, "│", row_style);
            } else if (
                remaining ==
                terminal_constants::PREVIEW_DIMMER_ROW_OFFSET
            ) {
                append_segment(line, "│", row_style);
            }
        } else {
            const std::size_t maximum =
                preview_width -
                terminal_constants::PREVIEW_PREFIX_WIDTH -
                terminal_constants::PREVIEW_BORDER_RESERVED_COLUMNS;
            const std::size_t display_width =
                tab_expanded_display_width(content, maximum);
            if (display_width > maximum) {
                (void)append_tab_expanded_text(
                    line,
                    content,
                    maximum,
                    row_style,
                    true
                );
            } else {
                (void)append_tab_expanded_text(
                    line,
                    content,
                    maximum,
                    row_style,
                    false
                );
                const std::size_t padding =
                    display_width < maximum
                        ? maximum - display_width
                        : 0;
                if (padding > 0) {
                    append_segment(
                        line,
                        " ",
                        row_style,
                        kernels::TerminalForeground::Default,
                        padding
                    );
                }
            }
            append_segment(line, " │");
        }

        if (buffer.append(line)) {
            ++rendered_lines;
        }
    }

    kernels::TerminalLine bottom_separator{
        .segments = {},
        .segment_count = 0,
        .selected = false
    };
    append_segment(bottom_separator, "└");
    if (preview_width >
        terminal_constants::PREVIEW_BORDER_RESERVED_COLUMNS) {
        append_segment(
            bottom_separator,
            "─",
            kernels::TerminalStyle::Normal,
            kernels::TerminalForeground::Default,
            preview_width -
                terminal_constants::PREVIEW_BORDER_RESERVED_COLUMNS
        );
    }
    if (preview_width >
        terminal_constants::PREVIEW_DIMMER_ROW_OFFSET) {
        append_segment(bottom_separator, "┘");
    }
    if (buffer.append(bottom_separator)) {
        ++rendered_lines;
    }

    return rendered_lines;
}

std::size_t PreviewRenderer::render_zoom(
    TerminalLineBuffer& buffer,
    std::span<const std::string> preview_lines,
    kernels::TerminalSize terminal,
    std::size_t preview_height,
    std::size_t scroll_offset
) const noexcept {
    if (terminal.cols == 0 || preview_height == 0) {
        return 0;
    }

    static constexpr std::array<std::string_view, 10> digits{
        "0", "1", "2", "3", "4", "5", "6", "7", "8", "9"
    };

    std::size_t rendered_lines = 0;
    const bool overflow =
        scroll_offset > 0 ||
        scroll_offset + preview_height <
            preview_lines.size();
    for (std::size_t i = 0; i < preview_height; ++i) {
        const std::size_t line_index =
            scroll_offset + i;
        const std::string_view content =
            line_index < preview_lines.size()
                ? preview_lines[line_index]
                : std::string_view{};
        if (line_index >= preview_lines.size()) {
            kernels::TerminalLine blank_line{
                .segments = {},
                .segment_count = 0,
                .selected = false
            };
            append_segment(
                blank_line,
                " ",
                kernels::TerminalStyle::Normal,
                kernels::TerminalForeground::Default,
                terminal.cols
            );
            if (buffer.append(blank_line)) {
                ++rendered_lines;
            }
            continue;
        }
        kernels::TerminalStyle row_style =
            kernels::TerminalStyle::Normal;
        if (overflow && scroll_offset > 0) {
            if (i == 0) {
                row_style = kernels::TerminalStyle::Dimmer;
            } else if (
                i ==
                terminal_constants::PREVIEW_DIMMER_ROW_OFFSET
            ) {
                row_style = kernels::TerminalStyle::Dim;
            }
        }
        if (overflow &&
            scroll_offset + preview_height <
                preview_lines.size()) {
            if (i +
                    terminal_constants::PREVIEW_DIM_ROW_OFFSET ==
                preview_height) {
                row_style = kernels::TerminalStyle::Dim;
            } else if (
                i +
                    terminal_constants::PREVIEW_DIMMER_ROW_OFFSET ==
                preview_height
            ) {
                row_style = kernels::TerminalStyle::Dimmer;
            }
        }
        kernels::TerminalLine line{
            .segments = {},
            .segment_count = 0,
            .selected = false
        };

        const std::size_t gutter_width =
            terminal_constants::ZOOM_GUTTER_WIDTH;
        const std::size_t text_gap =
            terminal_constants::ZOOM_GUTTER_TEXT_GAP;
        if (terminal.cols >= gutter_width) {
            std::size_t line_number =
                line_index + std::size_t{1};
            line_number =
                std::min<std::size_t>(line_number, 9999);
            std::array<std::size_t, 4> number_digits{};
            std::size_t digit_count = 0;
            std::size_t remaining = line_number;
            while (remaining > 0 &&
                   digit_count < number_digits.size()) {
                number_digits[number_digits.size() -
                              digit_count -
                              1] =
                    remaining % 10;
                remaining /= 10;
                ++digit_count;
            }
            if (digit_count == 0) {
                number_digits[number_digits.size() - 1] = 0;
                digit_count = 1;
            }

            const std::size_t leading_spaces =
                terminal_constants::ZOOM_GUTTER_NUMBER_WIDTH -
                digit_count;
            if (leading_spaces > 0) {
                append_segment(
                    line,
                    " ",
                    kernels::TerminalStyle::Normal,
                    kernels::TerminalForeground::Default,
                    leading_spaces,
                    kernels::TerminalBackground::DarkGrey
                );
            }
            for (std::size_t digit_index =
                     number_digits.size() - digit_count;
                 digit_index < number_digits.size();
                 ++digit_index) {
                append_segment(
                    line,
                    digits[number_digits[digit_index]],
                    kernels::TerminalStyle::Normal,
                    kernels::TerminalForeground::Default,
                    1,
                    kernels::TerminalBackground::DarkGrey
                );
            }
            append_segment(
                line,
                ":",
                kernels::TerminalStyle::Normal,
                kernels::TerminalForeground::Default,
                1,
                kernels::TerminalBackground::DarkGrey
            );
        }

        if (terminal.cols > gutter_width &&
            text_gap == terminal_constants::ZOOM_GUTTER_TEXT_GAP) {
            append_segment(line, " ");
        }

        const std::size_t text_width =
            terminal.cols >=
                    gutter_width +
                    text_gap
                ? terminal.cols -
                    gutter_width -
                    text_gap
                : 0;
        if (text_width == 0) {
            // The terminal is too narrow to add a text column.
        } else {
            const std::size_t display_width =
                tab_expanded_display_width(content, text_width);
            (void)append_tab_expanded_text(
                line,
                content,
                text_width,
                row_style,
                false
            );
            const std::size_t padding =
                display_width < text_width
                    ? text_width - display_width
                    : 0;
            if (padding > 0) {
                append_segment(
                    line,
                    " ",
                    row_style,
                    kernels::TerminalForeground::Default,
                    padding
                );
            }
        }

        if (buffer.append(line)) {
            ++rendered_lines;
        }
    }
    return rendered_lines;
}

} // namespace arex
