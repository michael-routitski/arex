#ifndef AREX_RENDERERS_LOCATION_HEADER_RENDERER_HPP
#define AREX_RENDERERS_LOCATION_HEADER_RENDERER_HPP

#include <arex/terminal_line_buffer.hpp>
#include <arex/options_state.hpp>
#include <arex/terminal_constants.hpp>

#include <array>
#include <cstddef>
#include <string_view>

namespace arex {

class LocationHeaderRenderer {
public:
    [[nodiscard]] std::size_t render(
        TerminalLineBuffer& buffer,
        std::string_view current_path,
        std::size_t terminal_cols
    ) noexcept;
    [[nodiscard]] std::size_t render(
        TerminalLineBuffer& buffer,
        std::string_view current_path,
        std::size_t terminal_cols,
        const OptionsState& state
    ) noexcept;
    [[nodiscard]] std::size_t render(
        TerminalLineBuffer& buffer,
        std::string_view current_path,
        std::size_t terminal_cols,
        const OptionsState& state,
        std::size_t longest_name
    ) noexcept;
    [[nodiscard]] std::size_t render(
        TerminalLineBuffer& buffer,
        std::string_view current_path,
        std::size_t terminal_cols,
        const OptionsState& state,
        std::size_t name_column_start,
        std::size_t size_column_start,
        std::size_t loc_column_start,
        std::size_t depth_column_start,
        std::size_t dirs_column_start,
        std::size_t files_column_start
    ) noexcept;

private:
    std::array<
        char,
        terminal_constants::RENDER_TEXT_BUFFER_CAPACITY
    > _path_text{};
    std::array<
        char,
        terminal_constants::RENDER_TEXT_BUFFER_CAPACITY
    > _table_text{};
};

} // namespace arex

#endif // AREX_RENDERERS_LOCATION_HEADER_RENDERER_HPP
