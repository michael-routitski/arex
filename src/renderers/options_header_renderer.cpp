#include <arex/renderers/options_header_renderer.hpp>

#include <arex/terminal_constants.hpp>

#include <algorithm>
#include <cstring>

namespace arex {

std::size_t OptionsHeaderRenderer::render(
    TerminalLineBuffer& buffer,
    std::size_t terminal_cols
) noexcept {
    return render(
        buffer,
        terminal_cols,
        OptionsState{}
    );
}

std::size_t OptionsHeaderRenderer::render(
    TerminalLineBuffer& buffer,
    std::size_t terminal_cols,
    const OptionsState& state
) noexcept {
    if (terminal_cols == 0) {
        return 0;
    }

    std::fill(_line_text.begin(), _line_text.end(), '\0');
    bool all_enabled = true;
    for (std::size_t i = 0; i < OptionsState::count_value; ++i) {
        if (!state.is_enabled(i)) {
            all_enabled = false;
            break;
        }
    }

    if (all_enabled) {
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
                    .style = kernels::TerminalStyle::Bold,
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

    static constexpr std::array<
        std::string_view,
        OptionsState::count_value
    > option_labels{
        "[1] Size",
        "[2] Depth",
        "[3] Count",
        "[4] LOC Count",
        "[5] Attr",
        "[6] Created",
        "[7] Modified",
        "[8] Preview"
    };

    kernels::TerminalLine line{
        .segments = {},
        .segment_count = 0,
        .selected = false,
        .background = kernels::TerminalBackground::DarkGrey
    };
    std::size_t offset = 0;
    for (std::size_t i = 0;
         i < OptionsState::count_value &&
         offset < terminal_cols &&
         line.segment_count < line.segments.size();
         ++i) {
        const std::size_t prefix_size =
            i == 0
                ? std::size_t{0}
                : terminal_constants::PREVIEW_PREFIX_WIDTH;
        const std::size_t remaining =
            terminal_cols - offset;
        const std::size_t available =
            remaining > prefix_size
                ? remaining - prefix_size
                : std::size_t{0};
        if (available == 0) {
            break;
        }
        if (offset + prefix_size > _line_text.size()) {
            break;
        }

        if (prefix_size > 0) {
            _line_text[offset++] = ' ';
            _line_text[offset++] = ' ';
        }

        const std::size_t text_size =
            std::min(
                std::min(
                    available,
                    option_labels[i].size()
                ),
                _line_text.size() - offset
            );
        if (text_size == 0) {
            break;
        }
        std::memcpy(
            _line_text.data() + offset,
            option_labels[i].data(),
            text_size
        );

        const std::size_t segment_start =
            i == 0 ? std::size_t{0} : offset - prefix_size;
        line.segments[line.segment_count++] =
            kernels::TerminalTextSegment{
                .text = std::string_view(
                    _line_text.data() + segment_start,
                    prefix_size + text_size
                ),
                .style = state.is_enabled(i)
                    ? kernels::TerminalStyle::Bold
                    : kernels::TerminalStyle::Dim,
                .foreground = kernels::TerminalForeground::Default
            };
        offset += text_size;
    }

    return line.segment_count > 0 && buffer.append(line)
        ? 1
        : 0;
}

} // namespace arex
