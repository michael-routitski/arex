#include <arex/menu_navigator.hpp>

#include <cassert>

int main() {
    arex::MenuNavigator navigator;
    const bool initialized = navigator.initialize(1, nullptr);
    assert(initialized && "MenuNavigator should initialize in the workspace");
    assert(navigator.running() && "MenuNavigator should start running");
    assert(navigator.render_state().menu_items.size() >= 1);
    assert(!navigator.render_state().current_path.empty());
    assert(navigator.render_state().status_message.empty());

    navigator.scanned_items().clear();
    for (std::size_t i = 0; i < 30; ++i) {
        navigator.scanned_items().push_back({
            .name = "item-" + std::to_string(i),
            .type = arex::FileType::Regular
        });
    }
    navigator.selected_index() = 5;
    navigator.render_state().selected_index = 5;
    navigator.render_state().menu_viewport_start = 3;
    navigator.render_state().menu_viewport_end = 17;

    navigator.handle_key(arex::kernels::KeyCode::PageDown);
    assert(navigator.selected_index() == 16);
    assert(navigator.render_state().menu_viewport_start == 16);
    assert(navigator.render_state().menu_viewport_start_override);

    navigator.render_state().menu_viewport_start = 16;
    navigator.render_state().menu_viewport_end = 31;
    navigator.handle_key(arex::kernels::KeyCode::PageDown);
    assert(navigator.selected_index() == 30);
    assert(!navigator.render_state().menu_viewport_start_override);

    navigator.render_state().menu_viewport_start = 3;
    navigator.render_state().menu_viewport_end = 17;
    navigator.handle_key(arex::kernels::KeyCode::PageUp);
    assert(navigator.selected_index() == 0);
    assert(navigator.render_state().menu_viewport_start_override);
    assert(navigator.render_state().menu_viewport_start == 0);

    navigator.render_state().menu_viewport_start = 20;
    navigator.render_state().menu_viewport_end = 35;
    navigator.handle_key(arex::kernels::KeyCode::PageUp);
    assert(navigator.selected_index() == 5);
    assert(navigator.render_state().menu_viewport_start_override);
    assert(navigator.render_state().menu_viewport_start == 5);

    navigator.render_state().menu_viewport_start = 0;
    navigator.render_state().menu_viewport_end = 14;
    navigator.handle_key(arex::kernels::KeyCode::PageUp);
    assert(navigator.selected_index() == 0);
    assert(!navigator.render_state().menu_viewport_start_override);

    return 0;
}
