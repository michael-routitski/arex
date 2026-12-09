#include <arex/menu_actions.hpp>
#include <arex/fs_manager.hpp>
#include <arex/settings.hpp>

#include <cassert>
#include <filesystem>
#include <string>

int main() {
    arex::TerminalCanvas canvas;
    arex::kernels::KeyboardKernel keyboard_kernel;
    arex::MenuNavigator navigator;
    arex::FsManager& fs_manager =
        navigator.fs_manager();
    arex::DirectoryScanner scanner(fs_manager);
    arex::MenuActions actions(
        canvas,
        keyboard_kernel,
        scanner,
        fs_manager,
        navigator.current_dir(),
        navigator.scanned_items(),
        navigator.selected_index(),
        navigator.render_state(),
        canvas.terminal_input_renderer()
    );

    const std::filesystem::path target =
        std::filesystem::current_path() / "test-file.txt";
    actions.open_file(target);
    assert(navigator.render_state().menu_items.size() >= 8);
    arex::settings().available_editors.clear();
    arex::settings().available_editors.push_back(
        arex::AvailableEditor{
            .display_name = "Vim",
            .executable = "vim"
        }
    );
    actions.open_file(target);
    bool saw_vim_action = false;
    for (const arex::MenuItem& item :
         navigator.render_state().menu_items) {
        if (item.name == "Open with Vim") {
            saw_vim_action = true;
            break;
        }
    }
    assert(saw_vim_action);
    arex::MenuEvent hotkey_event =
        actions.handle_key(arex::kernels::KeyCode::Insert);
    assert(hotkey_event.type ==
           arex::MenuEventType::OpenTerminalInput);
    arex::TerminalInputRenderer& hotkey_input =
        canvas.terminal_input_renderer();
    assert(hotkey_input.prompt() == "New file name:");
    hotkey_input.close();

    hotkey_event =
        actions.handle_key(arex::kernels::KeyCode::ShiftInsert);
    assert(hotkey_event.type ==
           arex::MenuEventType::OpenTerminalInput);
    assert(hotkey_input.prompt() == "New Dir Name:");
    hotkey_input.close();

    hotkey_event =
        actions.handle_key(arex::kernels::KeyCode::Delete);
    assert(hotkey_event.type ==
           arex::MenuEventType::OpenTerminalInput);
    assert(hotkey_input.prompt().find("Delete ") == 0);
    hotkey_input.close();
    bool saw_file_create_action = false;
    bool saw_directory_create_action = false;
    for (const arex::MenuItem& item :
         navigator.render_state().menu_items) {
        saw_file_create_action =
            saw_file_create_action || item.name == "New file";
        saw_directory_create_action =
            saw_directory_create_action || item.name == "New dir";
    }
    assert(saw_file_create_action);
    assert(saw_directory_create_action);

    actions.open_directory(target.parent_path());
    saw_file_create_action = false;
    saw_directory_create_action = false;
    for (const arex::MenuItem& item :
         navigator.render_state().menu_items) {
        saw_file_create_action =
            saw_file_create_action || item.name == "New file";
        saw_directory_create_action =
            saw_directory_create_action ||
            item.name == "New dir";
    }
    assert(saw_file_create_action);
    assert(saw_directory_create_action);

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

    const std::filesystem::path temp_directory =
        std::filesystem::temp_directory_path() /
        "arex-new-actions-test";
    std::filesystem::remove_all(temp_directory);
    std::filesystem::create_directory(temp_directory);
    navigator.current_dir() = temp_directory;
    assert(scanner.scan(temp_directory, navigator.scanned_items()));

    actions.open_directory(temp_directory);
    std::size_t new_file_index =
        navigator.render_state().menu_items.size();
    for (std::size_t i = 0;
         i < navigator.render_state().menu_items.size();
         ++i) {
        if (navigator.render_state().menu_items[i].name ==
            "New file") {
            new_file_index = i;
            break;
        }
    }
    assert(new_file_index <
           navigator.render_state().menu_items.size());
    for (std::size_t i = 0; i < new_file_index; ++i) {
        (void)actions.handle_key(arex::kernels::KeyCode::Down);
    }
    arex::MenuEvent input_event =
        actions.handle_key(arex::kernels::KeyCode::Enter);
    assert(input_event.type ==
           arex::MenuEventType::OpenTerminalInput);
    arex::TerminalInputRenderer& input =
        canvas.terminal_input_renderer();
    assert(input.prompt() == "New file name:");
    for (const char character : std::string("created.txt")) {
        input.append_character(character);
    }
    assert(input.input_text() == "created.txt");
    assert(input.handle_key(arex::kernels::KeyCode::Enter) ==
           arex::TerminalInputEvent::Submitted);
    assert(std::filesystem::is_regular_file(
        temp_directory / "created.txt"
    ));

    actions.open_directory(temp_directory);
    new_file_index =
        navigator.render_state().menu_items.size();
    for (std::size_t i = 0;
         i < navigator.render_state().menu_items.size();
         ++i) {
        if (navigator.render_state().menu_items[i].name ==
            "New file") {
            new_file_index = i;
            break;
        }
    }
    for (std::size_t i = 0; i < new_file_index; ++i) {
        (void)actions.handle_key(arex::kernels::KeyCode::Down);
    }
    (void)actions.handle_key(arex::kernels::KeyCode::Enter);
    for (const char character : std::string("created.txt")) {
        input.append_character(character);
    }
    assert(input.handle_key(arex::kernels::KeyCode::Enter) ==
           arex::TerminalInputEvent::Handled);
    assert(input.error_message() == "File already exists");
    input.close();

    actions.open_directory(temp_directory);
    std::size_t new_directory_index =
        navigator.render_state().menu_items.size();
    for (std::size_t i = 0;
         i < navigator.render_state().menu_items.size();
         ++i) {
        if (navigator.render_state().menu_items[i].name ==
            "New dir") {
            new_directory_index = i;
            break;
        }
    }
    assert(new_directory_index <
           navigator.render_state().menu_items.size());
    for (std::size_t i = 0; i < new_directory_index; ++i) {
        (void)actions.handle_key(arex::kernels::KeyCode::Down);
    }
    (void)actions.handle_key(arex::kernels::KeyCode::Enter);
    assert(input.prompt() == "New Dir Name:");
    for (const char character : std::string("created-dir")) {
        input.append_character(character);
    }
    assert(input.handle_key(arex::kernels::KeyCode::Enter) ==
           arex::TerminalInputEvent::Submitted);
    assert(std::filesystem::is_directory(
        temp_directory / "created-dir"
    ));

    actions.open_file(temp_directory / "created.txt");
    std::size_t delete_file_index =
        navigator.render_state().menu_items.size();
    for (std::size_t i = 0;
         i < navigator.render_state().menu_items.size();
         ++i) {
        if (navigator.render_state().menu_items[i].name ==
            "Delete file") {
            delete_file_index = i;
            break;
        }
    }
    assert(delete_file_index <
           navigator.render_state().menu_items.size());
    for (std::size_t i = 0; i < delete_file_index; ++i) {
        (void)actions.handle_key(arex::kernels::KeyCode::Down);
    }
    (void)actions.handle_key(arex::kernels::KeyCode::Enter);
    assert(input.prompt() ==
           "Delete created.txt [y/N]? ");
    assert(input.prompt_foreground() ==
           arex::kernels::TerminalForeground::Yellow);
    for (const char character : std::string("y")) {
        input.append_character(character);
    }
    assert(input.handle_key(arex::kernels::KeyCode::Enter) ==
           arex::TerminalInputEvent::Submitted);
    assert(!std::filesystem::exists(
        temp_directory / "created.txt"
    ));

    actions.open_directory(temp_directory / "created-dir");
    std::size_t delete_directory_index =
        navigator.render_state().menu_items.size();
    for (std::size_t i = 0;
         i < navigator.render_state().menu_items.size();
         ++i) {
        if (navigator.render_state().menu_items[i].name ==
            "Delete dir") {
            delete_directory_index = i;
            break;
        }
    }
    assert(delete_directory_index <
           navigator.render_state().menu_items.size());
    for (std::size_t i = 0; i < delete_directory_index; ++i) {
        (void)actions.handle_key(arex::kernels::KeyCode::Down);
    }
    (void)actions.handle_key(arex::kernels::KeyCode::Enter);
    assert(input.prompt() ==
           "Delete created-dir [y/N]? ");
    assert(input.prompt_foreground() ==
           arex::kernels::TerminalForeground::Yellow);
    for (const char character : std::string("n")) {
        input.append_character(character);
    }
    assert(input.handle_key(arex::kernels::KeyCode::Enter) ==
           arex::TerminalInputEvent::Submitted);
    assert(std::filesystem::is_directory(
        temp_directory / "created-dir"
    ));

    actions.open_directory(temp_directory / "created-dir");
    delete_directory_index =
        navigator.render_state().menu_items.size();
    for (std::size_t i = 0;
         i < navigator.render_state().menu_items.size();
         ++i) {
        if (navigator.render_state().menu_items[i].name ==
            "Delete dir") {
            delete_directory_index = i;
            break;
        }
    }
    for (std::size_t i = 0; i < delete_directory_index; ++i) {
        (void)actions.handle_key(arex::kernels::KeyCode::Down);
    }
    (void)actions.handle_key(arex::kernels::KeyCode::Enter);
    for (const char character : std::string("y")) {
        input.append_character(character);
    }
    assert(input.handle_key(arex::kernels::KeyCode::Enter) ==
           arex::TerminalInputEvent::Submitted);
    assert(!std::filesystem::exists(
        temp_directory / "created-dir"
    ));

    std::filesystem::remove_all(temp_directory);

    return 0;
}
