#ifndef AREX_RENDERERS_PREVIEW_RENDERER_HPP
#define AREX_RENDERERS_PREVIEW_RENDERER_HPP

#include <arex/kernels/terminal_kernel.hpp>
#include <arex/terminal_line_buffer.hpp>
#include <arex/terminal_constants.hpp>

#include <cstddef>
#include <span>
#include <string>

namespace arex {

struct PreviewLayout {
    kernels::TerminalSize terminal{};
    std::size_t pane_width{0};
    std::size_t content_height{0};
};

class PreviewRenderer {
public:
    [[nodiscard]] PreviewLayout calculate_layout(
        kernels::TerminalSize terminal,
        std::size_t fixed_rows
    ) const noexcept;

    [[nodiscard]] std::size_t render(
        TerminalLineBuffer& buffer,
        std::span<const std::string> preview_lines,
        bool preview_overflow,
        kernels::TerminalSize terminal,
        std::size_t preview_height
    ) const noexcept;
    [[nodiscard]] std::size_t render_zoom(
        TerminalLineBuffer& buffer,
        std::span<const std::string> preview_lines,
        kernels::TerminalSize terminal,
        std::size_t preview_height,
        std::size_t scroll_offset
    ) const noexcept;

};

} // namespace arex

#endif // AREX_RENDERERS_PREVIEW_RENDERER_HPP
