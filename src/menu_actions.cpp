#include <arex/menu_actions.hpp>

#include "actions/cat.hpp"
#include "actions/command.hpp"
#include "actions/copy.hpp"
#include "actions/copy_full.hpp"
#include "actions/copy_relative.hpp"
#include "actions/cut.hpp"
#include "actions/delete_directory.hpp"
#include "actions/delete_file.hpp"
#include "actions/default.hpp"
#include "actions/less.hpp"
#include "actions/ls.hpp"
#include "actions/more.hpp"
#include "actions/new_directory.hpp"
#include "actions/new_file.hpp"
#include "actions/paste.hpp"
#include "actions/tree.hpp"
#include "actions/tree_directory.hpp"

#include <arex/settings.hpp>

#include <system_error>

namespace arex {

MenuActions::MenuActions(
    TerminalCanvas& canvas,
    kernels::KeyboardKernel& keyboard_kernel,
    DirectoryScanner& scanner,
    FsManager& fs_manager,
    std::filesystem::path& current_dir,
    std::vector<DirectoryItem>& scanned_items,
    std::size_t& navigation_selected_index,
    RenderState& render_state
)
    : _canvas(canvas),
      _keyboard_kernel(keyboard_kernel),
      _scanner(scanner),
      _fs_manager(fs_manager),
      _current_dir(current_dir),
      _scanned_items(scanned_items),
      _navigation_selected_index(navigation_selected_index),
      _render_state(render_state),
      _owned_terminal_input_renderer{},
      _terminal_input_renderer(canvas.terminal_input_renderer()) {}

MenuActions::MenuActions(
    TerminalCanvas& canvas,
    kernels::KeyboardKernel& keyboard_kernel,
    DirectoryScanner& scanner,
    FsManager& fs_manager,
    std::filesystem::path& current_dir,
    std::vector<DirectoryItem>& scanned_items,
    std::size_t& navigation_selected_index,
    RenderState& render_state,
    TerminalInputRenderer& terminal_input_renderer
)
    : _canvas(canvas),
      _keyboard_kernel(keyboard_kernel),
      _scanner(scanner),
      _fs_manager(fs_manager),
      _current_dir(current_dir),
      _scanned_items(scanned_items),
      _navigation_selected_index(navigation_selected_index),
      _render_state(render_state),
      _owned_terminal_input_renderer{},
      _terminal_input_renderer(terminal_input_renderer) {}

void MenuActions::rebuild_render_menu() {
    _render_state.menu_items.clear();
    _render_state.menu_items.reserve(_actions.size());
    for (const ActionItem& action : _actions) {
        _render_state.menu_items.push_back(MenuItem{
            .name = action.label,
            .kind = ItemKind::Action,
            .file_size = 0
        });
    }
}

ActionContext MenuActions::make_action_context() {
    return ActionContext{
        .target = _target,
        .current_dir = _current_dir,
        .clipboard = _clipboard,
        .canvas = _canvas,
        .keyboard_kernel = _keyboard_kernel,
        .scanner = _scanner,
        .scanned_items = _scanned_items,
        .render_state = _render_state,
        .terminal_input_renderer = _terminal_input_renderer,
        .fs_manager = _fs_manager
    };
}

void MenuActions::open_file(const std::filesystem::path& target) {
    _target = target;
    _actions.clear();
    _actions.push_back(make_cat_action());

    std::error_code ec;
    const std::filesystem::path relative =
        _fs_manager.relative(target, _current_dir, ec);
    const std::string relative_value =
        ec ? target.filename().string() : relative.string();
    const std::string full_value = target.lexically_normal().string();

    _actions.push_back({
        "Copy Path `" + relative_value + "`",
        "",
        {},
        ActionExecution::Builtin,
        copy_relative_action
    });
    _actions.push_back({
        "Copy Path `" + full_value + "`",
        "",
        {},
        ActionExecution::Builtin,
        copy_full_action
    });
    _actions.push_back(make_default_action());
    _actions.push_back(make_more_action());
    _actions.push_back(make_less_action());
    for (const AvailableEditor& editor :
         settings().available_editors) {
        _actions.push_back({
            "Open with " + editor.display_name,
            editor.executable,
            {"{}"},
            ActionExecution::Foreground,
            execute_foreground_command
        });
    }
    _actions.push_back(make_new_file_action());
    _actions.push_back(make_new_directory_action());
    _actions.push_back(make_delete_file_action());
    _actions.push_back({
        "cut",
        "",
        {},
        ActionExecution::Builtin,
        cut_action
    });
    _actions.push_back({
        "copy",
        "",
        {},
        ActionExecution::Builtin,
        copy_action
    });
    if (_clipboard.has_content) {
        _actions.push_back({
            "paste (" + _clipboard.source_path.filename().string() + ")",
            "",
            {},
            ActionExecution::Builtin,
            paste_action
        });
    }

    _selected_index = 0;
    rebuild_render_menu();
    _render_state.selected_index = 0;
    _render_state.status_message =
        "[File Actions] Target: " + target.filename().string() +
        " (Esc to cancel)";
}

void MenuActions::open_directory(const std::filesystem::path& target) {
    _target = target;
    _actions.clear();

    std::error_code ec;
    const std::filesystem::path relative =
        _fs_manager.relative(
            target,
            target.parent_path(),
            ec
        );
    const std::string relative_value =
        ec ? target.filename().string() : relative.string();
    const std::string full_value = target.lexically_normal().string();

    _actions.push_back({
        "Copy Path `" + relative_value + "`",
        "",
        {},
        ActionExecution::Builtin,
        copy_relative_action
    });
    _actions.push_back({
        "Copy Path `" + full_value + "`",
        "",
        {},
        ActionExecution::Builtin,
        copy_full_action
    });
    _actions.push_back({
        "cut",
        "",
        {},
        ActionExecution::Builtin,
        cut_action
    });
    _actions.push_back({
        "copy",
        "",
        {},
        ActionExecution::Builtin,
        copy_action
    });
    if (_clipboard.has_content) {
        _actions.push_back({
            "paste (" + _clipboard.source_path.filename().string() + ")",
            "",
            {},
            ActionExecution::Builtin,
            paste_action
        });
    }
    _actions.push_back(make_new_file_action());
    _actions.push_back(make_new_directory_action());
    _actions.push_back(make_delete_directory_action());
    _actions.push_back(make_ls_action());
    _actions.push_back(make_tree_action());
    _actions.push_back(make_tree_directory_action());

    _selected_index = 0;
    rebuild_render_menu();
    _render_state.selected_index = 0;
    _render_state.status_message =
        "[Folder Actions] Target: " + target.filename().string() +
        " (Esc to cancel)";
}

void MenuActions::close(bool clear_status) {
    _terminal_input_renderer.close();
    _render_state.selected_index = _navigation_selected_index;
    _render_state.terminal_input_visible = false;
    if (clear_status) {
        _render_state.status_message.clear();
    }
    _actions.clear();
}

void MenuActions::start_new_file() {
    ActionContext context = make_action_context();
    const ActionItem action = make_new_file_action();
    (void)action.execute(context, action);
}

void MenuActions::start_new_directory() {
    ActionContext context = make_action_context();
    const ActionItem action = make_new_directory_action();
    (void)action.execute(context, action);
}

void MenuActions::start_delete_file(
    const std::filesystem::path& target
) {
    _target = target;
    ActionContext context = make_action_context();
    const ActionItem action = make_delete_file_action();
    (void)action.execute(context, action);
}

void MenuActions::start_delete_directory(
    const std::filesystem::path& target
) {
    _target = target;
    ActionContext context = make_action_context();
    const ActionItem action = make_delete_directory_action();
    (void)action.execute(context, action);
}

MenuEvent MenuActions::handle_key(kernels::KeyCode key) {
    _render_state.menu_viewport_start_override = false;

    switch (key) {
        case kernels::KeyCode::Insert: {
            start_new_file();
            if (_terminal_input_renderer.is_active()) {
                _render_state.terminal_input_visible = true;
                return {
                    MenuEventType::OpenTerminalInput,
                    _target
                };
            }
            break;
        }
        case kernels::KeyCode::ShiftInsert: {
            start_new_directory();
            if (_terminal_input_renderer.is_active()) {
                _render_state.terminal_input_visible = true;
                return {
                    MenuEventType::OpenTerminalInput,
                    _target
                };
            }
            break;
        }
        case kernels::KeyCode::Delete: {
            std::error_code ec;
            if (_fs_manager.is_directory(_target, ec) &&
                !ec) {
                start_delete_directory(_target);
            } else {
                start_delete_file(_target);
            }
            if (_terminal_input_renderer.is_active()) {
                _render_state.terminal_input_visible = true;
                return {
                    MenuEventType::OpenTerminalInput,
                    _target
                };
            }
            break;
        }
        case kernels::KeyCode::Up:
            if (_selected_index > 0) {
                --_selected_index;
                _render_state.selected_index = _selected_index;
            }
            break;
        case kernels::KeyCode::Down:
            if (_selected_index + 1 < _actions.size()) {
                ++_selected_index;
                _render_state.selected_index = _selected_index;
            }
            break;
        case kernels::KeyCode::PageUp:
            if (_render_state.menu_viewport_start > 0) {
                const std::size_t visible_count =
                    _render_state.menu_viewport_end >
                        _render_state.menu_viewport_start
                        ? _render_state.menu_viewport_end -
                            _render_state.menu_viewport_start
                        : 0;
                _selected_index =
                    visible_count > 0 &&
                    _render_state.menu_viewport_start > visible_count
                        ? _render_state.menu_viewport_start -
                            visible_count
                        : 0;
                _render_state.menu_viewport_start = _selected_index;
                _render_state.menu_viewport_start_override = true;
            } else {
                _selected_index = 0;
            }
            _render_state.selected_index = _selected_index;
            break;
        case kernels::KeyCode::PageDown:
            if (_render_state.menu_viewport_end > 0 &&
                _render_state.menu_viewport_end < _actions.size()) {
                _selected_index = _render_state.menu_viewport_end - 1;
                _render_state.menu_viewport_start = _selected_index;
                _render_state.menu_viewport_start_override = true;
            } else {
                _selected_index = _actions.empty() ? 0 : _actions.size() - 1;
            }
            _render_state.selected_index = _selected_index;
            break;
        case kernels::KeyCode::Enter:
        case kernels::KeyCode::Right: {
            if (_actions.empty()) {
                break;
            }

            const ActionItem& chosen = _actions[_selected_index];
            if (chosen.execute != nullptr) {
                ActionContext context = make_action_context();
                chosen.execute(context, chosen);
            }

            if (_terminal_input_renderer.is_active()) {
                _render_state.terminal_input_visible = true;
                return {
                    MenuEventType::OpenTerminalInput,
                    _target
                };
            }

            close(false);
            return {MenuEventType::CloseActions, _target};
        }
        case kernels::KeyCode::Escape:
        case kernels::KeyCode::Left:
        case kernels::KeyCode::Backspace:
            close();
            return {MenuEventType::CloseActions, _target};
        default:
            break;
    }
    return MenuEvent{};
}

} // namespace arex
