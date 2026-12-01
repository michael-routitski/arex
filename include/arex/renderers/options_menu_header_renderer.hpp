#ifndef AREX_RENDERERS_OPTIONS_MENU_HEADER_RENDERER_HPP
#define AREX_RENDERERS_OPTIONS_MENU_HEADER_RENDERER_HPP

#include <arex/terminal_line_buffer.hpp>

#include <cstddef>

namespace arex {

class OptionsMenuHeaderRenderer {
public:
    [[nodiscard]] std::size_t render(
        TerminalLineBuffer& buffer,
        std::size_t terminal_cols
    ) noexcept;
};

} // namespace arex

#endif // AREX_RENDERERS_OPTIONS_MENU_HEADER_RENDERER_HPP
