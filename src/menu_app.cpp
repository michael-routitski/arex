#include <arex/menu_app.hpp>

#include <arex/kernels/terminal_kernel.hpp>
#include <arex/terminal_constants.hpp>

namespace arex {

MenuApp::MenuApp()
    : _actions(
          _navigator.canvas(),
          _navigator.keyboard_kernel(),
          _navigator.scanner(),
          _navigator.current_dir(),
          _navigator.scanned_items(),
          _navigator.selected_index(),
          _navigator.render_state()
      ),
      _options(
          _navigator.options_state(),
          _navigator.selected_index(),
          _navigator.render_state()
      ) {}

int MenuApp::run(int argc, char** argv) {
    if (!_navigator.initialize(argc, argv)) {
        kernels::TerminalKernel terminal_kernel;
        const std::string failure_message =
            "Failed to read launch directory: " +
            _navigator.current_dir().string();
        kernels::TerminalLine error_line{
            .segments = {
                kernels::TerminalTextSegment{
                    .text = terminal_constants::ERROR_LABEL,
                    .style = kernels::TerminalStyle::Bold,
                    .foreground = kernels::TerminalForeground::Red
                },
                kernels::TerminalTextSegment{
                    .text = failure_message,
                    .style = kernels::TerminalStyle::Bold,
                    .foreground = kernels::TerminalForeground::Red
                }
            },
            .segment_count = 2,
            .selected = false
        };
        terminal_kernel.write_line(error_line);
        return 1;
    }

    _navigator.canvas().enter_alternate_screen();

    while (_navigator.running()) {
        _navigator.render();

        const kernels::KeyCode key =
            _navigator.keyboard_kernel().read_key_blocking();
        const MenuEvent event =
            _mode == MenuMode::Navigation
                ? _navigator.handle_key(key)
                : _mode == MenuMode::Options
                    ? _options.handle_key(key)
                    : _actions.handle_key(key);

        if (event.type == MenuEventType::OpenFileActions) {
            _actions.open_file(event.target);
            _mode = MenuMode::FileActions;
        } else if (event.type == MenuEventType::OpenDirectoryActions) {
            _actions.open_directory(event.target);
            _mode = MenuMode::DirectoryActions;
        } else if (event.type == MenuEventType::CloseActions) {
            _navigator.refresh();
            _mode = MenuMode::Navigation;
        } else if (event.type == MenuEventType::OpenOptions) {
            _options.open();
            _mode = MenuMode::Options;
        } else if (event.type == MenuEventType::CloseOptions) {
            _navigator.refresh();
            _mode = MenuMode::Navigation;
        } else if (event.type == MenuEventType::Exit) {
            _navigator.leave_alternate_screen();
            break;
        }
    }

    _navigator.leave_alternate_screen();
    return 0;
}

} // namespace arex
