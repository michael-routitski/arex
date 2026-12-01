#include <arex/renderers/options_menu_header_renderer.hpp>

#include <algorithm>
#include <string_view>

namespace arex {

std::size_t OptionsMenuHeaderRenderer::render(
    TerminalLineBuffer& buffer,
    std::size_t terminal_cols
) noexcept {
    if (terminal_cols == 0) {
        return 0;
    }

    static constexpr std::string_view title = " [Options] ";
    static constexpr std::string_view instructions =
        "Left/Esc to close, Right/Enter to toggle";

    std::size_t rendered_lines = 0;
    kernels::TerminalLine title_line{
        .segments = {
            kernels::TerminalTextSegment{
                .text = title.substr(
                    0,
                    std::min(title.size(), terminal_cols)
                ),
                .style = kernels::TerminalStyle::Bold,
                .foreground =
                    kernels::TerminalForeground::Default
            }
        },
        .segment_count = 1,
        .selected = false,
        .background = kernels::TerminalBackground::DarkGrey
    };
    if (buffer.append(title_line)) {
        ++rendered_lines;
    }

    kernels::TerminalLine instruction_line{
        .segments = {
            kernels::TerminalTextSegment{
                .text = instructions.substr(
                    0,
                    std::min(instructions.size(), terminal_cols)
                ),
                .style = kernels::TerminalStyle::Dim,
                .foreground =
                    kernels::TerminalForeground::Default
            }
        },
        .segment_count = 1,
        .selected = false,
        .background = kernels::TerminalBackground::DarkGrey
    };
    if (buffer.append(instruction_line)) {
        ++rendered_lines;
    }

    return rendered_lines;
}

} // namespace arex
