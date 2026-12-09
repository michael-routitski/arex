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
            assert(item.attributes[0] != '\0');
            assert(item.created_text[0] != '\0');
            assert(item.modified_text[0] != '\0');
            assert(item.directory_size_status ==
                   arex::DirectorySizeStatus::None);
            assert(item.directory_depth_status ==
                   arex::DirectorySizeStatus::None);
            assert(item.directory_count_status ==
                   arex::DirectorySizeStatus::None);
            assert(item.directory_loc_status ==
                   arex::DirectorySizeStatus::None);
        }
    }
    assert(saw_directory);

    std::size_t first_regular_index =
        navigator.scanned_items().size();
    for (std::size_t i = 0;
         i < navigator.scanned_items().size();
         ++i) {
        if (navigator.scanned_items()[i].type ==
            arex::FileType::Regular) {
            first_regular_index = i;
            break;
        }
    }
    if (first_regular_index <
        navigator.scanned_items().size()) {
        navigator.selected_index() = first_regular_index;
        navigator.render_state().selected_index =
            first_regular_index;
        navigator.handle_key(
            arex::kernels::KeyCode::Backslash
        );
        assert(navigator.render_state().preview_zoom);
        assert(!navigator.render_state().preview_zoom_path.empty());
        assert(!navigator.render_state().preview_lines.empty());

        navigator.handle_key(
            arex::kernels::KeyCode::Down
        );
        navigator.handle_key(
            arex::kernels::KeyCode::PageDown
        );
        navigator.handle_key(
            arex::kernels::KeyCode::Right
        );
        navigator.handle_key(
            arex::kernels::KeyCode::Backslash
        );
        assert(!navigator.render_state().preview_zoom);
        assert(navigator.render_state().preview_zoom_path.empty());

        const arex::MenuEvent delete_file_event =
            navigator.handle_key(
                arex::kernels::KeyCode::Delete
            );
        assert(delete_file_event.type ==
               arex::MenuEventType::OpenDeleteFileInput);
        assert(delete_file_event.target ==
               navigator.current_dir() /
               navigator.scanned_items()[first_regular_index].name);
    }

    const arex::MenuEvent insert_event =
        navigator.handle_key(arex::kernels::KeyCode::Insert);
    assert(insert_event.type ==
           arex::MenuEventType::OpenNewFileInput);
    assert(insert_event.target == navigator.current_dir());

    const arex::MenuEvent shift_insert_event =
        navigator.handle_key(
            arex::kernels::KeyCode::ShiftInsert
        );
    assert(shift_insert_event.type ==
           arex::MenuEventType::OpenNewDirectoryInput);
    assert(shift_insert_event.target ==
           navigator.current_dir());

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
        navigator.handle_key(arex::kernels::KeyCode::One);
        bool saw_scanner_change = false;
        for (std::size_t i = 0; i < 1000; ++i) {
            if (navigator.poll_directory_size_updates()) {
                saw_scanner_change = true;
            }
            std::this_thread::sleep_for(
                std::chrono::milliseconds(1)
            );
        }
        assert(saw_scanner_change);

        for (const arex::MenuItem& item :
             navigator.render_state().menu_items) {
            if (item.kind == arex::ItemKind::Directory) {
                assert(item.directory_size_status ==
                       arex::DirectorySizeStatus::Ready);
                assert(item.directory_loc_status ==
                       arex::DirectorySizeStatus::None);
            }
        }

        navigator.handle_key(arex::kernels::KeyCode::Two);
        navigator.handle_key(arex::kernels::KeyCode::Three);
        navigator.handle_key(arex::kernels::KeyCode::Four);
        for (std::size_t i = 0; i < 1000; ++i) {
            (void)navigator.poll_directory_size_updates();
            std::this_thread::sleep_for(
                std::chrono::milliseconds(1)
            );
        }

        for (const arex::MenuItem& item :
             navigator.render_state().menu_items) {
            if (item.kind == arex::ItemKind::Directory &&
                item.directory_size_status ==
                    arex::DirectorySizeStatus::Ready) {
                assert(item.directory_depth_status ==
                       arex::DirectorySizeStatus::Ready);
                assert(item.directory_count_status ==
                       arex::DirectorySizeStatus::Ready);
                break;
            }
        }

        const std::string first_directory_name =
            navigator.scanned_items()[first_directory_index].name;
        const std::filesystem::path launch_directory =
            navigator.current_dir();
        navigator.selected_index() = first_directory_index;
        navigator.render_state().selected_index =
            first_directory_index;
        (void)navigator.handle_key(
            arex::kernels::KeyCode::Enter
        );
        assert(navigator.current_dir() != launch_directory);
        navigator.handle_key(arex::kernels::KeyCode::Home);
        assert(navigator.current_dir() == launch_directory);
        assert(navigator.selected_index() == 0);
        const arex::MenuEvent delete_directory_event =
            navigator.handle_key(
                arex::kernels::KeyCode::Delete
            );
        assert(delete_directory_event.type ==
               arex::MenuEventType::OpenDeleteDirectoryInput);
        assert(delete_directory_event.target ==
               navigator.current_dir() /
               navigator.scanned_items()[first_directory_index].name);
        (void)navigator.handle_key(
            arex::kernels::KeyCode::Enter
        );
        assert(navigator.current_dir() !=
               std::filesystem::path{});
        (void)navigator.handle_key(
            arex::kernels::KeyCode::Left
        );
        assert(navigator.selected_index() <
               navigator.scanned_items().size());
        assert(navigator.scanned_items()[navigator.selected_index()].name ==
               first_directory_name);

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

    navigator.handle_key(arex::kernels::KeyCode::One);
    assert(!navigator.render_state().options.is_enabled(
               arex::OptionIndex::Size
           ));
    assert(navigator.render_state().options.is_enabled(
               arex::OptionIndex::DirDepth
           ));
    assert(navigator.render_state().options.is_enabled(
               arex::OptionIndex::DirCount
           ));
    for (const arex::MenuItem& item :
         navigator.render_state().menu_items) {
        if (item.kind == arex::ItemKind::Directory) {
            assert(item.directory_size_status ==
                   arex::DirectorySizeStatus::None);
            assert(item.directory_size == 0);
        }
    }

    navigator.handle_key(arex::kernels::KeyCode::One);
    assert(navigator.render_state().options.is_enabled(
               arex::OptionIndex::Size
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

    navigator.handle_key(arex::kernels::KeyCode::Four);
    assert(!navigator.render_state().options.is_enabled(
               arex::OptionIndex::LocCount
           ));
    navigator.handle_key(arex::kernels::KeyCode::Four);

    navigator.handle_key(arex::kernels::KeyCode::Five);
    assert(!navigator.render_state().options.is_enabled(
               arex::OptionIndex::Attributes
           ));
    for (const arex::MenuItem& item :
         navigator.render_state().menu_items) {
        if (item.kind == arex::ItemKind::Directory ||
            item.kind == arex::ItemKind::File) {
            assert(item.attributes[0] == '\0');
        }
    }
    navigator.handle_key(arex::kernels::KeyCode::Five);

    navigator.handle_key(arex::kernels::KeyCode::Six);
    assert(!navigator.render_state().options.is_enabled(
               arex::OptionIndex::Created
           ));
    for (const arex::MenuItem& item :
         navigator.render_state().menu_items) {
        if (item.kind == arex::ItemKind::Directory ||
            item.kind == arex::ItemKind::File) {
            assert(item.created_text[0] == '\0');
        }
    }
    navigator.handle_key(arex::kernels::KeyCode::Six);

    navigator.handle_key(arex::kernels::KeyCode::Seven);
    assert(!navigator.render_state().options.is_enabled(
               arex::OptionIndex::Modified
           ));
    for (const arex::MenuItem& item :
         navigator.render_state().menu_items) {
        if (item.kind == arex::ItemKind::Directory ||
            item.kind == arex::ItemKind::File) {
            assert(item.modified_text[0] == '\0');
        }
    }
    navigator.handle_key(arex::kernels::KeyCode::Seven);

    navigator.handle_key(arex::kernels::KeyCode::Two);
    assert(!navigator.render_state().options.is_enabled(
               arex::OptionIndex::DirDepth
           ));
    for (const arex::MenuItem& item :
         navigator.render_state().menu_items) {
        if (item.kind == arex::ItemKind::Directory) {
            assert(item.directory_depth_status ==
                   arex::DirectorySizeStatus::None);
        }
    }
    navigator.handle_key(arex::kernels::KeyCode::Two);
    assert(navigator.render_state().options.is_enabled(
               arex::OptionIndex::DirDepth
           ));
    for (const arex::MenuItem& item :
         navigator.render_state().menu_items) {
        if (item.kind == arex::ItemKind::Directory) {
            assert(item.directory_depth_status ==
                   arex::DirectorySizeStatus::Waiting ||
                   item.directory_depth_status ==
                   arex::DirectorySizeStatus::Ready);
        }
    }

    navigator.handle_key(arex::kernels::KeyCode::Three);
    assert(!navigator.render_state().options.is_enabled(
               arex::OptionIndex::DirCount
           ));
    for (const arex::MenuItem& item :
         navigator.render_state().menu_items) {
        if (item.kind == arex::ItemKind::Directory) {
            assert(item.directory_count_status ==
                   arex::DirectorySizeStatus::None);
        }
    }
    navigator.handle_key(arex::kernels::KeyCode::Three);
    assert(navigator.render_state().options.is_enabled(
               arex::OptionIndex::DirCount
           ));
    for (const arex::MenuItem& item :
         navigator.render_state().menu_items) {
        if (item.kind == arex::ItemKind::Directory) {
            assert(item.directory_count_status ==
                   arex::DirectorySizeStatus::Waiting ||
                   item.directory_count_status ==
                   arex::DirectorySizeStatus::Ready);
        }
    }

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
