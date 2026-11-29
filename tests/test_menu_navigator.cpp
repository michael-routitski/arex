#include <arex/menu_navigator.hpp>

#include <cassert>
#include <chrono>
#include <filesystem>
#include <string>
#include <thread>

int main() {
    arex::MenuNavigator navigator;
    const bool initialized = navigator.initialize(1, nullptr);
    assert(initialized && "MenuNavigator should initialize in the workspace");
    assert(navigator.running() && "MenuNavigator should start running");
    assert(navigator.render_state().menu_items.size() >= 1);
    assert(!navigator.render_state().current_path.empty());
    assert(navigator.render_state().status_message.empty());

    bool saw_directory = false;
    for (const arex::MenuItem& item :
         navigator.render_state().menu_items) {
        if (item.kind == arex::ItemKind::Directory) {
            saw_directory = true;
            assert(item.directory_size_status ==
                   arex::DirectorySizeStatus::Waiting ||
                   item.directory_size_status ==
                   arex::DirectorySizeStatus::Ready);
        }
    }
    assert(saw_directory);

    std::size_t first_directory_index =
        navigator.scanned_items().size();
    for (std::size_t i = 0;
         i < navigator.scanned_items().size();
         ++i) {
        if (navigator.scanned_items()[i].type ==
            arex::FileType::Directory) {
            first_directory_index = i;
            break;
        }
    }

    if (first_directory_index <
        navigator.scanned_items().size()) {
        for (std::size_t i = 0; i < 1000; ++i) {
            (void)navigator.poll_directory_size_updates();
            std::this_thread::sleep_for(
                std::chrono::milliseconds(1)
            );
        }

        const std::string first_directory_name =
            navigator.scanned_items()[first_directory_index].name;
        navigator.selected_index() = first_directory_index;
        navigator.render_state().selected_index =
            first_directory_index;
        (void)navigator.handle_key(
            arex::kernels::KeyCode::Enter
        );
        assert(navigator.current_dir() !=
               std::filesystem::path{});
        (void)navigator.handle_key(
            arex::kernels::KeyCode::Left
        );

        bool returned_directory_is_ready = false;
        for (const arex::MenuItem& item :
             navigator.render_state().menu_items) {
            if (item.kind == arex::ItemKind::Directory &&
                item.name == first_directory_name) {
                returned_directory_is_ready =
                    item.directory_size_status ==
                    arex::DirectorySizeStatus::Ready;
                break;
            }
        }
        assert(returned_directory_is_ready);
    }

    navigator.handle_key(arex::kernels::KeyCode::Two);
    assert(!navigator.render_state().options.is_enabled(
               arex::OptionIndex::DirSize
           ));
    for (const arex::MenuItem& item :
         navigator.render_state().menu_items) {
        if (item.kind == arex::ItemKind::Directory) {
            assert(item.directory_size_status ==
                   arex::DirectorySizeStatus::None);
            assert(item.directory_size == 0);
        }
    }

    navigator.handle_key(arex::kernels::KeyCode::Two);
    assert(navigator.render_state().options.is_enabled(
               arex::OptionIndex::DirSize
           ));
    for (const arex::MenuItem& item :
         navigator.render_state().menu_items) {
        if (item.kind == arex::ItemKind::Directory) {
            assert(item.directory_size_status ==
                   arex::DirectorySizeStatus::Waiting ||
                   item.directory_size_status ==
                   arex::DirectorySizeStatus::Ready);
        }
    }

    (void)navigator.poll_directory_size_updates();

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
