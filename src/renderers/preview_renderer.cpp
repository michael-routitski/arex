#include <arex/renderers/preview_renderer.hpp>

#include <arex/terminal_constants.hpp>

#include <algorithm>
#include <cstring>

namespace arex {

namespace {

using TerminalSegment = kernels::TerminalTextSegment;

TerminalSegment make_segment(
    std::string_view text,
    kernels::TerminalStyle style =
        kernels::TerminalStyle::Normal,
    kernels::TerminalForeground foreground =
        kernels::TerminalForeground::Default
) noexcept {
    return TerminalSegment{
        .text = text,
        .style = style,
        .foreground = foreground
    };
}

void append_segment(
    kernels::TerminalLine& line,
    std::string_view text,
    kernels::TerminalStyle style =
        kernels::TerminalStyle::Normal,
    kernels::TerminalForeground foreground =
        kernels::TerminalForeground::Default
) noexcept {
    if (line.segment_count < line.segments.size()) {
        line.segments[line.segment_count++] =
            make_segment(text, style, foreground);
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
        return std::min<std::size_t>(2, contents.size() - offset);
    }
    if ((first & 0xF0U) == 0xE0U) {
        return std::min<std::size_t>(3, contents.size() - offset);
    }
    if ((first & 0xF8U) == 0xF0U) {
        return std::min<std::size_t>(4, contents.size() - offset);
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

template <std::size_t Size>
void append_text(
    std::array<char, Size>& buffer,
    std::size_t& size,
    std::string_view text
) noexcept {
    if (text.size() > buffer.size() - size) {
        return;
    }
    std::memcpy(buffer.data() + size, text.data(), text.size());
    size += text.size();
}

template <std::size_t Size>
void build_top_separator(
    std::array<char, Size>& buffer,
    std::size_t& size,
    std::size_t preview_width
) noexcept {
    std::fill(buffer.begin(), buffer.end(), '\0');
    size = 0;
    if (preview_width == 0) {
        return;
    }

    static constexpr std::string_view top_corner = "┌";
    static constexpr std::string_view top_right = "┐";
    static constexpr std::string_view horizontal = "─";

    if (preview_width >
        terminal_constants::PREVIEW_TOP_LABEL_WIDTH) {
        static constexpr std::string_view top_label =
            "┌─ Preview ";
        append_text(buffer, size, top_label);
        std::size_t width =
            terminal_constants::PREVIEW_TOP_LABEL_WIDTH;
        while (width + 1 < preview_width) {
            append_text(buffer, size, horizontal);
            ++width;
        }
        append_text(buffer, size, top_right);
    } else {
        append_text(buffer, size, top_corner);
        std::size_t width = 1;
        while (width + 1 < preview_width) {
            append_text(buffer, size, horizontal);
            ++width;
        }
        if (preview_width > 1) {
            append_text(buffer, size, top_right);
        }
    }
}

template <std::size_t Size>
void build_bottom_separator(
    std::array<char, Size>& buffer,
    std::size_t& size,
    std::size_t preview_width
) noexcept {
    std::fill(buffer.begin(), buffer.end(), '\0');
    size = 0;
    if (preview_width == 0) {
        return;
    }

    static constexpr std::string_view bottom_left = "└";
    static constexpr std::string_view bottom_right = "┘";
    static constexpr std::string_view horizontal = "─";
    append_text(buffer, size, bottom_left);
    std::size_t width = 1;
    while (width + 1 < preview_width) {
        append_text(buffer, size, horizontal);
        ++width;
    }
    if (preview_width > 1) {
        append_text(buffer, size, bottom_right);
    }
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
        .pane_width = std::min(
            terminal.cols,
            terminal_constants::PREVIEW_MAX_WIDTH
        ),
        .content_height = available_height / 3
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
    const std::size_t preview_width =
        std::min(
            terminal.cols,
            terminal_constants::PREVIEW_MAX_WIDTH
        );

    std::size_t top_size = 0;
    build_top_separator(_top_separator, top_size, preview_width);
    kernels::TerminalLine top_separator{
        .segments = {},
        .segment_count = 0,
        .selected = false
    };
    if (top_size > 0) {
        append_segment(
            top_separator,
            std::string_view(_top_separator.data(), top_size)
        );
    }
    if (buffer.append(top_separator)) {
        ++rendered_lines;
    }

    const bool overflow =
        preview_overflow ||
        preview_lines.size() > preview_height;
    static constexpr std::string_view preview_padding =
        "                                                                                "
        "                                                                                ";

    for (std::size_t i = 0; i < preview_height; ++i) {
        kernels::TerminalStyle row_style =
            kernels::TerminalStyle::Normal;
        if (overflow) {
            if (i + 2 == preview_height) {
                row_style = kernels::TerminalStyle::Dim;
            } else if (i + 1 == preview_height) {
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
            terminal_constants::PREVIEW_PREFIX_WIDTH + 2) {
            const std::size_t remaining =
                preview_width >
                    terminal_constants::PREVIEW_PREFIX_WIDTH
                    ? preview_width -
                        terminal_constants::PREVIEW_PREFIX_WIDTH
                    : 0;
            if (remaining >= 2) {
                append_segment(line, " ", row_style);
                append_segment(line, "│", row_style);
            } else if (remaining == 1) {
                append_segment(line, "│", row_style);
            }
        } else {
            const std::size_t maximum =
                preview_width -
                terminal_constants::PREVIEW_PREFIX_WIDTH -
                2;
            const std::size_t character_count =
                utf8_character_count(content);
            if (character_count > maximum) {
                const std::size_t retained =
                    utf8_prefix_bytes(content, maximum);
                if (maximum >= 2) {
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
                        preview_padding.substr(0, padding),
                        row_style
                    );
                }
            }
            append_segment(line, " │");
        }

        if (buffer.append(line)) {
            ++rendered_lines;
        }
    }

    std::size_t bottom_size = 0;
    build_bottom_separator(
        _bottom_separator,
        bottom_size,
        preview_width
    );
    kernels::TerminalLine bottom_separator{
        .segments = {},
        .segment_count = 0,
        .selected = false
    };
    if (bottom_size > 0) {
        append_segment(
            bottom_separator,
            std::string_view(
                _bottom_separator.data(),
                bottom_size
            )
        );
    }
    if (buffer.append(bottom_separator)) {
        ++rendered_lines;
    }

    return rendered_lines;
}

} // namespace arex
