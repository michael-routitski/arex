#include <arex/menu_navigator.hpp>

#include <algorithm>
#include <filesystem>
#include <limits>
#include <arex/terminal_constants.hpp>

namespace arex {

MenuNavigator::MenuNavigator()
    : _scanner(_fs_manager),
      _directory_size_scanner(
          _fs_manager,
          directory_size_scanner_default_worker_count
      ),
      _previewer(
          _fs_manager,
          terminal_constants::PREVIEW_MAX_LINES + 1,
          file_previewer_default_max_bytes
      ) {
    _directory_metadata_cache.assign(
        directory_size_scanner_node_initial_capacity,
        {}
    );
    _directory_menu_indices.assign(
        directory_size_scanner_node_initial_capacity,
        std::numeric_limits<std::size_t>::max()
    );
}

bool MenuNavigator::initialize(int argc, char** argv) {
    std::error_code current_ec;
    _current_dir =
        _fs_manager.current_path(current_ec);
    if (current_ec) {
        return false;
    }
    if (argc > 1) {
        std::filesystem::path requested_path(argv[1]);
        std::error_code ec;
        if (_fs_manager.exists(requested_path, ec) &&
            _fs_manager.is_directory(requested_path, ec)) {
            _current_dir =
                _fs_manager.canonical(requested_path, ec);
        }
    }
    _initial_root = _current_dir;

    if (!_scanner.scan(_current_dir, _scanned_items)) {
        return false;
    }
    refresh();
    return true;
}

void MenuNavigator::render() {
    _canvas.render(_render_state);
}

void MenuNavigator::leave_alternate_screen() {
    abort_directory_size_scan();
    _canvas.leave_alternate_screen();
}


bool MenuNavigator::running() const noexcept {
    return _running;
}

TerminalCanvas& MenuNavigator::canvas() noexcept {
    return _canvas;
}

kernels::KeyboardKernel& MenuNavigator::keyboard_kernel() noexcept {
    return _keyboard_kernel;
}

DirectoryScanner& MenuNavigator::scanner() noexcept {
    return _scanner;
}

FsManager& MenuNavigator::fs_manager() noexcept {
    return _fs_manager;
}

std::filesystem::path& MenuNavigator::current_dir() noexcept {
    return _current_dir;
}

const std::filesystem::path& MenuNavigator::current_dir() const noexcept {
    return _current_dir;
}

std::vector<DirectoryItem>& MenuNavigator::scanned_items() noexcept {
    return _scanned_items;
}

RenderState& MenuNavigator::render_state() noexcept {
    return _render_state;
}

std::size_t& MenuNavigator::selected_index() noexcept {
    return _selected_index;
}

OptionsState& MenuNavigator::options_state() noexcept {
    return _render_state.options;
}

void MenuNavigator::refresh() {
    _render_state.current_path = _current_dir.string();
    _render_state.menu_viewport_start_override = false;
    reconcile_directory_size_scan();
    update_render_menu();
    update_preview();
}

} // namespace arex
