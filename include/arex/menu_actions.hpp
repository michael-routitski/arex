#ifndef AREX_MENU_ACTIONS_HPP
#define AREX_MENU_ACTIONS_HPP

#include <arex/directory_scanner.hpp>
#include <arex/fs_manager.hpp>
#include <arex/action.hpp>
#include <arex/kernels/keyboard_kernel.hpp>
#include <arex/menu_navigator.hpp>
#include <arex/terminal_canvas.hpp>

#include <filesystem>
#include <string>
#include <vector>

namespace arex {

class TerminalInputRenderer;

class MenuActions {
public:
    MenuActions(
        TerminalCanvas& canvas,
        kernels::KeyboardKernel& keyboard_kernel,
        DirectoryScanner& scanner,
        FsManager& fs_manager,
        std::filesystem::path& current_dir,
        std::vector<DirectoryItem>& scanned_items,
        std::size_t& navigation_selected_index,
        RenderState& render_state
    );
    MenuActions(
        TerminalCanvas& canvas,
        kernels::KeyboardKernel& keyboard_kernel,
        DirectoryScanner& scanner,
        FsManager& fs_manager,
        std::filesystem::path& current_dir,
        std::vector<DirectoryItem>& scanned_items,
        std::size_t& navigation_selected_index,
        RenderState& render_state,
        TerminalInputRenderer& terminal_input_renderer
    );

    void open_file(const std::filesystem::path& target);
    void open_directory(const std::filesystem::path& target);
    void start_new_file();
    void start_new_directory();
    void start_delete_file(const std::filesystem::path& target);
    void start_delete_directory(
        const std::filesystem::path& target
    );
    void close(bool clear_status = true);
    MenuEvent handle_key(kernels::KeyCode key);

private:
    void rebuild_render_menu();
    ActionContext make_action_context();

    TerminalCanvas& _canvas;
    kernels::KeyboardKernel& _keyboard_kernel;
    DirectoryScanner& _scanner;
    FsManager& _fs_manager;
    std::filesystem::path& _current_dir;
    std::vector<DirectoryItem>& _scanned_items;
    std::size_t& _navigation_selected_index;
    RenderState& _render_state;
    TerminalInputRenderer _owned_terminal_input_renderer;
    TerminalInputRenderer& _terminal_input_renderer;
    std::vector<ActionItem> _actions;
    std::filesystem::path _target;
    std::size_t _selected_index{0};
    ActionClipboard _clipboard{};
};

} // namespace arex

#endif // AREX_MENU_ACTIONS_HPP
