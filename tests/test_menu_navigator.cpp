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
    const arex::MenuItem& directory_actions_entry =
        navigator.render_state().menu_items[
            navigator.render_state().menu_items.size() - 2
        ];
    assert(directory_actions_entry.action_label ==
           arex::terminal_constants::ROOT_ACTION_LABEL);
    assert(directory_actions_entry.action_label_foreground ==
           arex::kernels::TerminalForeground::Yellow);
    assert(directory_actions_entry.action_name_foreground ==
           arex::kernels::TerminalForeground::Yellow);
    const arex::MenuItem& options_entry =
        navigator.render_state().menu_items.back();
    assert(options_entry.action_label ==
           arex::terminal_constants::OPTIONS_ACTION_LABEL);
    assert(options_entry.action_label_foreground ==
           arex::kernels::TerminalForeground::Magenta);
    assert(options_entry.action_name_foreground ==
           arex::kernels::TerminalForeground::Magenta);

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
    navigator.render_state().menu_viewport_end = 32;
    navigator.handle_key(arex::kernels::KeyCode::PageDown);
    assert(navigator.selected_index() == 31);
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

    navigator.handle_key(arex::kernels::KeyCode::Eight);
    assert(!navigator.render_state().options.is_enabled(
               arex::OptionIndex::Preview
           ));
    navigator.handle_key(arex::kernels::KeyCode::Eight);
    assert(navigator.render_state().options.is_enabled(
               arex::OptionIndex::Preview
           ));

    navigator.selected_index() =
        navigator.scanned_items().size() + 1;
    navigator.render_state().selected_index =
        navigator.selected_index();
    const arex::MenuEvent options_event =
        navigator.handle_key(arex::kernels::KeyCode::Enter);
    assert(options_event.type ==
           arex::MenuEventType::OpenOptions);

    return 0;
}
