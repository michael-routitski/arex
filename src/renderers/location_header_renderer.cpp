#include <arex/renderers/location_header_renderer.hpp>

#include <arex/terminal_constants.hpp>

#include <algorithm>
#include <cstring>

namespace arex {

std::size_t LocationHeaderRenderer::render(
    TerminalLineBuffer& buffer,
    std::string_view current_path,
    std::size_t terminal_cols
) noexcept {
    if (terminal_cols == 0) {
        return 0;
    }

    std::fill(_line_text.begin(), _line_text.end(), '\0');
    std::size_t line_size = 0;

    const std::size_t label_size =
        std::min(
            terminal_constants::LOCATION_LABEL.size(),
            terminal_cols
        );
    std::memcpy(
        _line_text.data(),
        terminal_constants::LOCATION_LABEL.data(),
        label_size
    );
    line_size += label_size;

    if (line_size < terminal_cols) {
        const std::size_t available =
            std::min(
                terminal_cols - line_size,
                current_path.size()
            );
        std::memcpy(
            _line_text.data() + line_size,
            current_path.data(),
            available
        );
        line_size += available;
    }

    const std::size_t displayed_size =
        std::min(line_size, _line_text.size());
    kernels::TerminalLine line{
        .segments = {
            kernels::TerminalTextSegment{
                .text = std::string_view(
                    _line_text.data(),
                    displayed_size
                ),
                .style = kernels::TerminalStyle::Normal,
                .foreground = kernels::TerminalForeground::Default
            }
        },
        .segment_count = 1,
        .selected = false,
        .background = kernels::TerminalBackground::DarkGrey
    };
    return buffer.append(line) ? 1 : 0;
}

} // namespace arex
