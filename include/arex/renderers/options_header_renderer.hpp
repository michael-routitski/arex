#ifndef AREX_RENDERERS_OPTIONS_HEADER_RENDERER_HPP
#define AREX_RENDERERS_OPTIONS_HEADER_RENDERER_HPP

#include <arex/terminal_line_buffer.hpp>
#include <arex/options_state.hpp>
#include <arex/terminal_constants.hpp>

#include <array>
#include <cstddef>
#include <string_view>

namespace arex {

class OptionsHeaderRenderer {
public:
    [[nodiscard]] std::size_t render(
        TerminalLineBuffer& buffer,
        std::size_t terminal_cols
    ) noexcept;
    [[nodiscard]] std::size_t render(
        TerminalLineBuffer& buffer,
        std::size_t terminal_cols,
        const OptionsState& state
    ) noexcept;

private:
    std::array<
        char,
        terminal_constants::RENDER_TEXT_BUFFER_CAPACITY
    > _line_text{};
};

} // namespace arex

#endif // AREX_RENDERERS_OPTIONS_HEADER_RENDERER_HPP
