#include <arex/menu_app.hpp>

#include <arex/kernels/terminal_kernel.hpp>
#include <arex/terminal_constants.hpp>

#include <chrono>
#include <thread>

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
    _navigator.render();
    constexpr std::chrono::milliseconds
        scanner_frame_interval{33};
    std::chrono::steady_clock::time_point
        last_scanner_redraw =
            std::chrono::steady_clock::now();
    bool scanner_redraw_pending = false;

    while (_navigator.running()) {
        const bool scanner_changed =
            _navigator.poll_directory_size_updates();
        if (scanner_changed) {
            scanner_redraw_pending = true;
        }
        bool should_render = false;

        const kernels::KeyCode key =
            _navigator.keyboard_kernel().read_key_nonblocking();
        if (key != kernels::KeyCode::None) {
            const MenuEvent event =
                _mode == MenuMode::Navigation
                    ? _navigator.handle_key(key)
                    : _mode == MenuMode::Options
                        ? _options.handle_key(key)
                        : _actions.handle_key(key);

            if (event.type == MenuEventType::OpenFileActions) {
                _actions.open_file(event.target);
                _mode = MenuMode::FileActions;
                should_render = true;
            } else if (
                event.type == MenuEventType::OpenDirectoryActions
            ) {
                _actions.open_directory(event.target);
                _mode = MenuMode::DirectoryActions;
                should_render = true;
            } else if (event.type == MenuEventType::CloseActions) {
                _navigator.refresh();
                _mode = MenuMode::Navigation;
                should_render = true;
            } else if (event.type == MenuEventType::OpenOptions) {
                _options.open();
                _mode = MenuMode::Options;
                should_render = true;
            } else if (event.type == MenuEventType::CloseOptions) {
                _navigator.refresh();
                _mode = MenuMode::Navigation;
                should_render = true;
            } else if (key != kernels::KeyCode::Unknown) {
                should_render = true;
            }

            if (!_navigator.running() &&
                key == kernels::KeyCode::Escape) {
                break;
            }
            if (should_render) {
                scanner_redraw_pending = false;
            }
        } else {
            std::this_thread::sleep_for(
                std::chrono::milliseconds(1)
            );
        }

        if (scanner_redraw_pending) {
            const auto now =
                std::chrono::steady_clock::now();
            if (now - last_scanner_redraw >=
                scanner_frame_interval) {
                should_render = true;
                last_scanner_redraw = now;
                scanner_redraw_pending = false;
            }
        }

        if (should_render) {
            _navigator.render();
        }
    }

    _navigator.leave_alternate_screen();
    return 0;
}

} // namespace arex
