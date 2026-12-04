#ifndef AREX_MENU_OPTIONS_HPP
#define AREX_MENU_OPTIONS_HPP

#include <arex/kernels/keyboard_kernel.hpp>
#include <arex/menu_navigator.hpp>
#include <arex/options_state.hpp>
#include <arex/terminal_canvas.hpp>

#include <array>
#include <cstddef>

namespace arex {

class MenuOptions {
public:
    MenuOptions(
        OptionsState& state,
        std::size_t& navigation_selected_index,
        RenderState& render_state
    ) noexcept;

    void open();
    void close(bool clear_status = true);
    [[nodiscard]] MenuEvent handle_key(kernels::KeyCode key);

private:
    void rebuild_render_menu();

    OptionsState& _state;
    std::size_t& _navigation_selected_index;
    RenderState& _render_state;
    std::array<
        OptionItem,
        OptionsState::menu_capacity_value
    > _option_items{};
    std::size_t _selected_index{0};
};

} // namespace arex

#endif // AREX_MENU_OPTIONS_HPP
