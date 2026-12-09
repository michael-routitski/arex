#include <arex/menu_navigator.hpp>

#include <algorithm>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>
#include <arex/terminal_constants.hpp>

namespace arex {

MenuEvent MenuNavigator::handle_key(kernels::KeyCode key) {
    const std::size_t total_menu_count =
        _scanned_items.size() +
        terminal_constants::ROOT_ACTION_ROW_COUNT;
    _render_state.menu_viewport_start_override = false;

    if (_render_state.preview_zoom) {
        const std::size_t visible_rows =
            zoom_preview_visible_rows();
        const std::size_t max_scroll =
            visible_rows < _render_state.preview_lines.size()
                ? _render_state.preview_lines.size() - visible_rows
                : std::size_t{0};

        switch (key) {
            case kernels::KeyCode::Up:
                if (_render_state.preview_scroll > 0) {
                    --_render_state.preview_scroll;
                }
                break;
            case kernels::KeyCode::Down:
                if (_render_state.preview_scroll < max_scroll) {
                    ++_render_state.preview_scroll;
                }
                break;
            case kernels::KeyCode::PageUp:
                _render_state.preview_scroll =
                    visible_rows <
                            _render_state.preview_scroll
                        ? _render_state.preview_scroll -
                            visible_rows
                        : std::size_t{0};
                break;
            case kernels::KeyCode::PageDown:
                _render_state.preview_scroll =
                    visible_rows > 0
                        ? std::min(
                            max_scroll,
                            _render_state.preview_scroll +
                                visible_rows
                        )
                        : std::size_t{0};
                break;
            case kernels::KeyCode::Home:
                _render_state.preview_scroll = 0;
                break;
            case kernels::KeyCode::End:
                _render_state.preview_scroll = max_scroll;
                break;
            case kernels::KeyCode::Left:
            case kernels::KeyCode::Backspace:
            case kernels::KeyCode::Backslash:
                close_preview_zoom();
                break;
            case kernels::KeyCode::Escape:
                abort_directory_size_scan();
                _running = false;
                break;
            case kernels::KeyCode::Right:
            case kernels::KeyCode::Enter:
                break;
            default:
                break;
        }
        return MenuEvent{};
    }

    switch (key) {
        case kernels::KeyCode::Up:
            if (_selected_index > 0) {
                --_selected_index;
                _render_state.selected_index = _selected_index;
                _render_state.status_message.clear();
                update_preview();
            }
            break;
        case kernels::KeyCode::Down:
            if (_selected_index + 1 < total_menu_count) {
                ++_selected_index;
                _render_state.selected_index = _selected_index;
                _render_state.status_message.clear();
                update_preview();
            }
            break;
        case kernels::KeyCode::Home:
            if (_current_dir != _initial_root) {
                std::vector<DirectoryItem> launch_items;
                if (_scanner.scan(_initial_root, launch_items)) {
                    _return_selection_names.clear();
                    _current_dir = _initial_root;
                    _scanned_items = std::move(launch_items);
                    _selected_index = 0;
                    _render_state.selected_index = 0;
                    _render_state.status_message.clear();
                    refresh();
                    break;
                }
            }
            _selected_index = 0;
            _render_state.selected_index = 0;
            _render_state.status_message.clear();
            update_preview();
            break;
        case kernels::KeyCode::End:
            _selected_index = total_menu_count - 1;
            _render_state.selected_index = _selected_index;
            _render_state.status_message.clear();
            update_preview();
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
            _render_state.status_message.clear();
            update_preview();
            break;
        case kernels::KeyCode::PageDown:
            if (_render_state.menu_viewport_end > 0 &&
                _render_state.menu_viewport_end < total_menu_count) {
                _selected_index = _render_state.menu_viewport_end - 1;
                _render_state.menu_viewport_start = _selected_index;
                _render_state.menu_viewport_start_override = true;
            } else {
                _selected_index = total_menu_count - 1;
            }
            _render_state.selected_index = _selected_index;
            _render_state.status_message.clear();
            update_preview();
            break;
        case kernels::KeyCode::Insert:
            return {
                MenuEventType::OpenNewFileInput,
                _current_dir
            };
        case kernels::KeyCode::ShiftInsert:
            return {
                MenuEventType::OpenNewDirectoryInput,
                _current_dir
            };
        case kernels::KeyCode::Delete:
            if (_selected_index < _scanned_items.size()) {
                const DirectoryItem& selected =
                    _scanned_items[_selected_index];
                const std::filesystem::path target =
                    _current_dir / selected.name;
                if (selected.type == FileType::Directory) {
                    return {
                        MenuEventType::OpenDeleteDirectoryInput,
                        target
                    };
                }
                if (selected.type == FileType::Regular) {
                    return {
                        MenuEventType::OpenDeleteFileInput,
                        target
                    };
                }
            }
            break;
        case kernels::KeyCode::Right:
        case kernels::KeyCode::Enter:
            if (_selected_index == _scanned_items.size() + 1) {
                return {MenuEventType::OpenOptions, {}};
            }
            if (_selected_index == _scanned_items.size()) {
                return {
                    MenuEventType::OpenDirectoryActions,
                    _current_dir
                };
            }
            if (_selected_index < _scanned_items.size()) {
                const DirectoryItem& selected =
                    _scanned_items[_selected_index];
                const std::string selected_name =
                    selected.name;
                const std::filesystem::path target =
                    _current_dir / selected.name;
                if (selected.type == FileType::Directory) {
                    std::error_code ec;
                    if (_scanner.scan(target, _scanned_items)) {
                        _return_selection_names.push_back(
                            selected_name
                        );
                        _current_dir =
                            _fs_manager.canonical(target, ec);
                        _selected_index = 0;
                        _render_state.selected_index = 0;
                        _render_state.status_message.clear();
                        refresh();
                    } else {
                        reconcile_directory_size_scan();
                        update_render_menu();
                    }
                } else {
                    return {
                        MenuEventType::OpenFileActions,
                        target
                    };
                }
            }
            break;
        case kernels::KeyCode::Left:
        case kernels::KeyCode::Backspace:
            if (_current_dir == _initial_root) {
                abort_directory_size_scan();
                _running = false;
            } else if (_current_dir.has_parent_path()) {
                const std::filesystem::path parent =
                    _current_dir.parent_path();
                if (_scanner.scan(parent, _scanned_items)) {
                    std::string return_selection_name;
                    if (!_return_selection_names.empty()) {
                        return_selection_name =
                            std::move(
                                _return_selection_names.back()
                            );
                        _return_selection_names.pop_back();
                    }
                    _current_dir = parent;
                    _selected_index = 0;
                    if (!return_selection_name.empty()) {
                        for (std::size_t item_index = 0;
                             item_index <
                                 _scanned_items.size();
                             ++item_index) {
                            if (_scanned_items[item_index].name ==
                                return_selection_name) {
                                _selected_index = item_index;
                                break;
                            }
                        }
                    }
                    _render_state.selected_index =
                        _selected_index;
                    _render_state.status_message.clear();
                    refresh();
                } else {
                    reconcile_directory_size_scan();
                    update_render_menu();
                }
            }
            break;
        case kernels::KeyCode::Escape:
            abort_directory_size_scan();
            _running = false;
            break;
        case kernels::KeyCode::One:
            _render_state.options.toggle(OptionIndex::Size);
            _render_state.status_message.clear();
            reconcile_directory_size_scan();
            update_render_menu();
            break;
        case kernels::KeyCode::Two:
            _render_state.options.toggle(OptionIndex::DirDepth);
            _render_state.status_message.clear();
            reconcile_directory_size_scan();
            update_render_menu();
            break;
        case kernels::KeyCode::Three:
            _render_state.options.toggle(OptionIndex::DirCount);
            _render_state.status_message.clear();
            reconcile_directory_size_scan();
            update_render_menu();
            break;
        case kernels::KeyCode::Four:
            _render_state.options.toggle(OptionIndex::LocCount);
            _render_state.status_message.clear();
            reconcile_directory_size_scan();
            update_render_menu();
            break;
        case kernels::KeyCode::Five:
            _render_state.options.toggle(OptionIndex::Attributes);
            _render_state.status_message.clear();
            update_render_menu();
            break;
        case kernels::KeyCode::Six:
            _render_state.options.toggle(OptionIndex::Created);
            _render_state.status_message.clear();
            update_render_menu();
            break;
        case kernels::KeyCode::Seven:
            _render_state.options.toggle(OptionIndex::Modified);
            _render_state.status_message.clear();
            update_render_menu();
            break;
        case kernels::KeyCode::Eight:
            _render_state.options.toggle(OptionIndex::Preview);
            _render_state.status_message.clear();
            break;
        case kernels::KeyCode::Backslash:
            open_preview_zoom();
            break;
        default:
            break;
    }

    return MenuEvent{};
}

} // namespace arex
