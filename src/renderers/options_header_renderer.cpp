#include <arex/renderers/options_header_renderer.hpp>

#include <arex/terminal_constants.hpp>

#include <algorithm>
#include <cstring>

namespace arex {

std::size_t OptionsHeaderRenderer::render(
    TerminalLineBuffer& buffer,
    std::size_t terminal_cols
) noexcept {
    if (terminal_cols == 0) {
        return 0;
    }

    std::fill(_line_text.begin(), _line_text.end(), '\0');
    const std::size_t text_size =
        std::min(
            std::min(
                terminal_constants::OPTIONS_HEADER_TEXT.size(),
                terminal_cols
            ),
            _line_text.size()
        );
    std::memcpy(
        _line_text.data(),
        terminal_constants::OPTIONS_HEADER_TEXT.data(),
        text_size
    );

    kernels::TerminalLine line{
        .segments = {
            kernels::TerminalTextSegment{
                .text = std::string_view(
                    _line_text.data(),
                    text_size
                ),
                .style = kernels::TerminalStyle::Normal,
                .foreground = kernels::TerminalForeground::Default
            }
        },
        .segment_count = text_size == 0
            ? std::size_t{0}
            : std::size_t{1},
        .selected = false,
        .background = kernels::TerminalBackground::DarkGrey
    };
    return buffer.append(line) ? 1 : 0;
}

} // namespace arex
