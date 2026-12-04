#ifndef AREX_RENDERERS_PREVIEW_HEADER_RENDERER_HPP
#define AREX_RENDERERS_PREVIEW_HEADER_RENDERER_HPP

#include <arex/terminal_line_buffer.hpp>
#include <arex/terminal_constants.hpp>

#include <cstddef>
#include <string_view>

namespace arex {

class PreviewHeaderRenderer {
public:
    [[nodiscard]] std::size_t render(
        TerminalLineBuffer& buffer,
        std::size_t terminal_cols,
        std::string_view full_path
    ) noexcept;
};

} // namespace arex

#endif // AREX_RENDERERS_PREVIEW_HEADER_RENDERER_HPP
