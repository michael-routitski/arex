#ifndef AREX_RENDERERS_MENU_RENDERER_HPP
#define AREX_RENDERERS_MENU_RENDERER_HPP

#include <arex/terminal_line_buffer.hpp>

#include <cstddef>
#include <span>

namespace arex {

struct MenuItem;

struct MenuViewport {
    std::size_t start{0};
    std::size_t end{0};
};

struct MenuRenderResult {
    MenuViewport viewport{};
    std::size_t rendered_lines{0};
};

class MenuRenderer {
public:
    [[nodiscard]] MenuRenderResult render(
        TerminalLineBuffer& buffer,
        std::span<const MenuItem> menu_items,
        std::size_t selected_index,
        std::size_t menu_height,
        bool start_override,
        std::size_t requested_start,
        std::size_t terminal_cols
    ) noexcept;
    [[nodiscard]] MenuRenderResult render(
        TerminalLineBuffer& buffer,
        std::span<const MenuItem> menu_items,
        std::size_t selected_index,
        std::size_t menu_height,
        bool start_override,
        std::size_t requested_start,
        std::size_t terminal_cols,
        std::size_t longest_name
    ) noexcept;
    [[nodiscard]] MenuRenderResult render(
        TerminalLineBuffer& buffer,
        std::span<const MenuItem> menu_items,
        std::size_t selected_index,
        std::size_t menu_height,
        bool start_override,
        std::size_t requested_start,
        std::size_t terminal_cols,
        std::size_t name_column_start,
        std::size_t size_column_start,
        std::size_t loc_column_start,
        std::size_t depth_column_start,
        std::size_t dirs_column_start,
        std::size_t files_column_start
    ) noexcept;
    [[nodiscard]] MenuRenderResult render(
        TerminalLineBuffer& buffer,
        std::span<const MenuItem> menu_items,
        std::size_t selected_index,
        std::size_t menu_height,
        bool start_override,
        std::size_t requested_start,
        std::size_t terminal_cols,
        std::size_t name_column_start,
        std::size_t size_column_start,
        std::size_t depth_column_start,
        std::size_t dirs_column_start,
        std::size_t files_column_start
    ) noexcept;

private:
    std::size_t _viewport_start{0};
};

} // namespace arex

#endif // AREX_RENDERERS_MENU_RENDERER_HPP
