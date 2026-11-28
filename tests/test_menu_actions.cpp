#include <arex/menu_actions.hpp>

#include <cassert>

int main() {
    arex::TerminalCanvas canvas;
    arex::kernels::KeyboardKernel keyboard_kernel;
    arex::DirectoryScanner scanner;
    arex::MenuNavigator navigator;
    arex::MenuActions actions(
        canvas,
        keyboard_kernel,
        scanner,
        navigator.current_dir(),
        navigator.scanned_items(),
        navigator.selected_index(),
        navigator.render_state()
    );

    const std::filesystem::path target =
        std::filesystem::current_path() / "test-file.txt";
    actions.open_file(target);
    assert(navigator.render_state().menu_items.size() >= 8);

    navigator.render_state().menu_viewport_start = 2;
    navigator.render_state().menu_viewport_end = 5;
    navigator.selected_index() = 3;
    navigator.render_state().selected_index = 3;

    actions.handle_key(arex::kernels::KeyCode::PageDown);
    assert(navigator.render_state().selected_index == 4);
    assert(navigator.render_state().menu_viewport_start == 4);
    assert(navigator.render_state().menu_viewport_start_override);

    navigator.render_state().menu_viewport_start = 2;
    navigator.render_state().menu_viewport_end = 5;
    actions.handle_key(arex::kernels::KeyCode::PageUp);
    assert(navigator.render_state().selected_index == 0);
    assert(navigator.render_state().menu_viewport_start_override);
    assert(navigator.render_state().menu_viewport_start == 0);

    navigator.render_state().menu_viewport_start = 0;
    navigator.render_state().menu_viewport_end = 8;
    actions.handle_key(arex::kernels::KeyCode::PageUp);
    assert(navigator.render_state().selected_index == 0);
    assert(!navigator.render_state().menu_viewport_start_override);

    return 0;
}
