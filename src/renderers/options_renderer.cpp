#include <arex/renderers/options_renderer.hpp>

#include <arex/terminal_constants.hpp>

#include <algorithm>

namespace arex {

OptionRenderResult OptionsRenderer::render(
    TerminalLineBuffer& buffer,
    std::span<const OptionItem> option_items,
    std::size_t selected_index,
    std::size_t options_height
) noexcept {
    OptionRenderResult result{};
    const std::size_t total = option_items.size();
    if (total == 0 || options_height == 0) {
        return result;
    }

    const std::size_t start =
        selected_index < total && selected_index >= options_height
            ? selected_index - options_height + 1
            : 0;
    const std::size_t end =
        start + std::min(options_height, total - start);
    for (std::size_t i = start; i < end; ++i) {
        const OptionItem& item = option_items[i];
        const bool selected =
            i == selected_index;
        kernels::TerminalLine line{
            .segments = {},
            .segment_count = 0,
            .selected = selected
        };

        line.segments[line.segment_count++] =
            kernels::TerminalTextSegment{
                .text = selected
                    ? terminal_constants::SELECTED_PREFIX
                    : terminal_constants::UNSELECTED_PREFIX,
                .style = kernels::TerminalStyle::Normal,
                .foreground = kernels::TerminalForeground::Default
            };
        line.segments[line.segment_count++] =
            kernels::TerminalTextSegment{
                .text = item.key,
                .style = selected
                    ? kernels::TerminalStyle::Bold
                    : kernels::TerminalStyle::Normal,
                .foreground = kernels::TerminalForeground::Magenta
            };
        line.segments[line.segment_count++] =
            kernels::TerminalTextSegment{
                .text = " ",
                .style = kernels::TerminalStyle::Normal,
                .foreground = kernels::TerminalForeground::Default
            };
        line.segments[line.segment_count++] =
            kernels::TerminalTextSegment{
                .text = item.label,
                .style = selected
                    ? kernels::TerminalStyle::Bold
                    : kernels::TerminalStyle::Normal,
                .foreground = kernels::TerminalForeground::Default
            };
        line.segments[line.segment_count++] =
            kernels::TerminalTextSegment{
                .text = item.enabled ? " ON" : " OFF",
                .style = kernels::TerminalStyle::Normal,
                .foreground = item.enabled
                    ? kernels::TerminalForeground::Green
                    : kernels::TerminalForeground::Red
            };

        if (buffer.append(line)) {
            ++result.rendered_lines;
        }
    }
    return result;
}

} // namespace arex
