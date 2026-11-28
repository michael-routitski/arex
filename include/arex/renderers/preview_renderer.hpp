#ifndef AREX_RENDERERS_PREVIEW_RENDERER_HPP
#define AREX_RENDERERS_PREVIEW_RENDERER_HPP

#include <arex/kernels/terminal_kernel.hpp>
#include <arex/terminal_line_buffer.hpp>
#include <arex/terminal_constants.hpp>

#include <array>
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

private:
    mutable std::array<
        char,
        terminal_constants::PREVIEW_MAX_WIDTH * 3 + 1
    > _top_separator{};
    mutable std::array<
        char,
        terminal_constants::PREVIEW_MAX_WIDTH * 3 + 1
    > _bottom_separator{};
};

} // namespace arex

#endif // AREX_RENDERERS_PREVIEW_RENDERER_HPP
