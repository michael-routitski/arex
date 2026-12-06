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

std::size_t utf8_character_count(
    std::string_view contents
) noexcept {
    std::size_t bytes = 0;
    std::size_t characters = 0;
    while (bytes < contents.size()) {
        const std::size_t sequence_size =
            utf8_sequence_size(contents, bytes);
        if (sequence_size == 0) {
            break;
        }
        bytes += sequence_size;
        ++characters;
    }
    return characters;
}

std::size_t utf8_prefix_bytes(
    std::string_view contents,
    std::size_t character_count
) noexcept {
    std::size_t bytes = 0;
    std::size_t characters = 0;
    while (bytes < contents.size() && characters < character_count) {
        const std::size_t sequence_size =
            utf8_sequence_size(contents, bytes);
        if (sequence_size == 0) {
            break;
        }
        bytes += sequence_size;
        ++characters;
    }
    return bytes;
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
            const std::size_t character_count =
                utf8_character_count(content);
            if (character_count > maximum) {
                const std::size_t retained =
                    utf8_prefix_bytes(content, maximum);
                if (maximum >=
                    terminal_constants::PREVIEW_BORDER_RESERVED_COLUMNS) {
                    std::size_t second_last = 0;
                    std::size_t last = 0;
                    std::size_t offset = 0;
                    while (offset < retained) {
                        second_last = last;
                        last = offset;
                        offset +=
                            utf8_sequence_size(content, offset);
                    }
                    append_segment(
                        line,
                        content.substr(0, second_last),
                        row_style
                    );
                    append_segment(
                        line,
                        content.substr(
                            second_last,
                            last - second_last
                        ),
                        kernels::TerminalStyle::Dim
                    );
                    append_segment(
                        line,
                        content.substr(last, retained - last),
                        kernels::TerminalStyle::Dimmer
                    );
                } else if (maximum == 1) {
                    append_segment(
                        line,
                        content.substr(
                            0,
                            utf8_sequence_size(content, 0)
                        ),
                        kernels::TerminalStyle::Dimmer
                    );
                }
            } else {
                append_segment(line, content, row_style);
                const std::size_t padding =
                    character_count < maximum
                        ? maximum - character_count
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
        const std::size_t character_count =
            utf8_character_count(content);
        if (text_width == 0) {
            // The terminal is too narrow to add a text column.
        } else if (character_count > text_width) {
            const std::size_t retained =
                utf8_prefix_bytes(content, text_width);
            append_segment(
                line,
                content.substr(0, retained),
                row_style
            );
        } else {
            append_segment(line, content, row_style);
            const std::size_t padding =
                character_count < text_width
                    ? text_width - character_count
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
