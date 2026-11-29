#ifndef AREX_RENDERERS_OPTIONS_RENDERER_HPP
#define AREX_RENDERERS_OPTIONS_RENDERER_HPP

#include <arex/terminal_line_buffer.hpp>

#include <cstddef>
#include <span>
#include <string_view>

namespace arex {

struct OptionItem {
    std::string_view key{};
    std::string_view label{};
    bool enabled{false};
};

struct OptionRenderResult {
    std::size_t rendered_lines{0};
};

class OptionsRenderer {
public:
    [[nodiscard]] OptionRenderResult render(
        TerminalLineBuffer& buffer,
        std::span<const OptionItem> option_items,
        std::size_t selected_index,
        std::size_t options_height
    ) noexcept;
};

} // namespace arex

#endif // AREX_RENDERERS_OPTIONS_RENDERER_HPP
