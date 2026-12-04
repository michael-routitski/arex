#include <arex/renderers/preview_header_renderer.hpp>

#include <algorithm>

namespace arex {

namespace {

std::size_t utf8_sequence_size(
    std::string_view text,
    std::size_t offset
) noexcept {
    if (offset >= text.size()) {
        return 0;
    }
    const unsigned char first =
        static_cast<unsigned char>(text[offset]);
    if ((first & 0x80U) == 0) {
        return 1;
    }
    if ((first & 0xE0U) == 0xC0U) {
        return std::min<std::size_t>(
            terminal_constants::UTF8_TWO_BYTE_SEQUENCE,
            text.size() - offset
        );
    }
    if ((first & 0xF0U) == 0xE0U) {
        return std::min<std::size_t>(
            terminal_constants::UTF8_THREE_BYTE_SEQUENCE,
            text.size() - offset
        );
    }
    if ((first & 0xF8U) == 0xF0U) {
        return std::min<std::size_t>(
            terminal_constants::UTF8_FOUR_BYTE_SEQUENCE,
            text.size() - offset
        );
    }
    return 1;
}

std::size_t utf8_prefix_bytes(
    std::string_view text,
    std::size_t character_count
) noexcept {
    std::size_t bytes = 0;
    std::size_t characters = 0;
    while (bytes < text.size() &&
           characters < character_count) {
        const std::size_t sequence_size =
            utf8_sequence_size(text, bytes);
        if (sequence_size == 0) {
            break;
        }
        bytes += sequence_size;
        ++characters;
    }
    return bytes;
}

} // namespace

std::size_t PreviewHeaderRenderer::render(
    TerminalLineBuffer& buffer,
    std::size_t terminal_cols,
    std::string_view full_path
) noexcept {
    if (terminal_cols == 0) {
        return 0;
    }

    static constexpr std::string_view prefix = "Viewing ";
    kernels::TerminalLine line{
        .segments = {},
        .segment_count = 0,
        .selected = false,
        .background = kernels::TerminalBackground::DarkGrey
    };

    if (terminal_cols <= prefix.size()) {
        line.segments[line.segment_count++] =
            kernels::TerminalTextSegment{
                .text = prefix.substr(0, terminal_cols),
                .style = kernels::TerminalStyle::Bold,
                .foreground =
                    kernels::TerminalForeground::Default
            };
        return buffer.append(line) ? 1 : 0;
    }

    line.segments[line.segment_count++] =
        kernels::TerminalTextSegment{
            .text = prefix,
            .style = kernels::TerminalStyle::Bold,
            .foreground =
                kernels::TerminalForeground::Default
        };

    const std::size_t path_width =
        terminal_cols - prefix.size();
    const std::size_t character_count =
        full_path.size() > path_width
            ? path_width
            : full_path.size();
    const std::size_t path_bytes =
        full_path.size() > path_width
            ? utf8_prefix_bytes(full_path, character_count)
            : full_path.size();
    line.segments[line.segment_count++] =
        kernels::TerminalTextSegment{
            .text = full_path.substr(0, path_bytes),
            .style = kernels::TerminalStyle::Bold,
            .foreground =
                kernels::TerminalForeground::Default
        };
    return buffer.append(line) ? 1 : 0;
}

} // namespace arex
