#include <arex/menu_options.hpp>

#include <cassert>

int main() {
    arex::OptionsState state;
    arex::RenderState render_state;
    std::size_t navigation_selected_index = 3;
    arex::MenuOptions options(
        state,
        navigation_selected_index,
        render_state
    );

    options.open();
    assert(render_state.options_menu_visible);
    assert(render_state.status_message.empty());
    assert(render_state.options_item_count == 8);
    assert(render_state.selected_index == 0);
    assert(!render_state.options_items[0].enabled);
    assert(render_state.options_items[4].enabled);
    assert(render_state.options_items[7].enabled);

    const arex::MenuEvent toggle_event =
        options.handle_key(arex::kernels::KeyCode::Right);
    assert(toggle_event.type == arex::MenuEventType::Handled);
    assert(state.is_enabled(arex::OptionIndex::Size));
    assert(render_state.options_items[0].enabled);

    (void)options.handle_key(arex::kernels::KeyCode::Eight);
    assert(!state.is_enabled(arex::OptionIndex::Preview));

    (void)options.handle_key(arex::kernels::KeyCode::Down);
    assert(render_state.selected_index == 1);

    const arex::MenuEvent close_event =
        options.handle_key(arex::kernels::KeyCode::Left);
    assert(close_event.type ==
           arex::MenuEventType::CloseOptions);
    assert(!render_state.options_menu_visible);
    assert(render_state.selected_index ==
           navigation_selected_index);

    return 0;
}
