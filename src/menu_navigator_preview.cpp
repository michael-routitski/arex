#include <arex/menu_navigator.hpp>

#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>
#include <arex/terminal_constants.hpp>

namespace arex {

void MenuNavigator::update_preview() {
    _render_state.preview_lines.clear();
    _render_state.preview_overflow = false;
    constexpr std::size_t max_lines =
        terminal_constants::PREVIEW_MAX_LINES;

    if (_scanned_items.empty() || _selected_index >= _scanned_items.size()) {
        if (_selected_index == _scanned_items.size()) {
            _render_state.preview_lines.emplace_back(
                "[ Folder Actions: Perform operations on current directory ]"
            );
        } else {
            _render_state.preview_lines.emplace_back("[ Empty Directory ]");
        }
        return;
    }

    const DirectoryItem& selected_item = _scanned_items[_selected_index];
    const std::filesystem::path target_path =
        _current_dir / selected_item.name;

    if (selected_item.type == FileType::Directory) {
        std::vector<DirectoryItem> dir_contents;
        if (_scanner.scan(target_path, dir_contents) && !dir_contents.empty()) {
            const std::size_t limit =
                max_lines > 1 ? max_lines - 1 : 1;
            const std::size_t count =
                std::min(limit, dir_contents.size());

            for (std::size_t i = 0; i < count; ++i) {
                const std::string prefix =
                    dir_contents[i].type == FileType::Directory
                        ? "[DIR]  "
                        : "       ";
                _render_state.preview_lines.push_back(
                    prefix + dir_contents[i].name
                );
            }

            if (dir_contents.size() > limit) {
                _render_state.preview_lines.emplace_back("...");
                _render_state.preview_overflow = true;
            }
        } else {
            _render_state.preview_lines.emplace_back("[ Empty Directory ]");
        }
        return;
    }

    PreviewResult result;
    if (_previewer.preview_file(target_path, _preview_buffer, result)) {
        if (result.is_binary) {
            _render_state.preview_lines.emplace_back("[ Binary File ]");
        } else if (result.is_empty) {
            _render_state.preview_lines.emplace_back("[ Empty File ]");
        } else {
            _render_state.preview_lines.reserve(result.lines.size());
            for (const auto line_view : result.lines) {
                _render_state.preview_lines.emplace_back(line_view);
            }
            _render_state.preview_overflow = result.has_overflow;
        }
    } else {
        _render_state.preview_lines.emplace_back(
            "[ Error reading preview ]"
        );
    }
}

void MenuNavigator::open_preview_zoom() {
    if (_selected_index >= _scanned_items.size()) {
        return;
    }

    const DirectoryItem& selected =
        _scanned_items[_selected_index];
    if (selected.type == FileType::Directory ||
        selected.type == FileType::Unknown ||
        selected.type == FileType::Other) {
        return;
    }

    const std::filesystem::path target =
        _current_dir / selected.name;
    std::error_code file_ec;
    if (!_fs_manager.is_regular_file(target, file_ec) ||
        file_ec) {
        return;
    }
    _render_state.preview_zoom_path =
        target.lexically_normal().string();
    _render_state.preview_lines.clear();
    _render_state.preview_overflow = false;
    _render_state.preview_scroll = 0;

    PreviewResult result;
    if (_previewer.read_entire_file(
            target,
            _preview_buffer,
            result
        )) {
        if (result.is_binary) {
            _render_state.preview_lines.emplace_back(
                "[ Binary File ]"
            );
        } else if (result.is_empty) {
            _render_state.preview_lines.emplace_back(
                "[ Empty File ]"
            );
        } else {
            _render_state.preview_lines.reserve(result.lines.size());
            for (const std::string_view line_view : result.lines) {
                _render_state.preview_lines.emplace_back(line_view);
            }
        }
    } else {
        _render_state.preview_lines.emplace_back(
            "[ Error reading preview ]"
        );
    }
    _render_state.preview_zoom = true;
}

void MenuNavigator::close_preview_zoom() {
    _render_state.preview_zoom = false;
    _render_state.preview_scroll = 0;
    _render_state.preview_zoom_path.clear();
    update_preview();
}

std::size_t MenuNavigator::zoom_preview_visible_rows() const noexcept {
    const TerminalSize terminal =
        TerminalCanvas::get_terminal_size();
    const std::size_t current_lines =
        std::min(
            terminal.rows,
            TerminalLineBuffer::capacity_value
        );
    return current_lines > 1
        ? current_lines - 1
        : std::size_t{0};
}

} // namespace arex
