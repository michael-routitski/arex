#include <arex/menu_app.hpp>

#include <arex/kernels/process_kernel.hpp>
#include <arex/kernels/terminal_kernel.hpp>
#include <arex/settings.hpp>
#include <arex/terminal_constants.hpp>

#include <chrono>
#include <thread>

namespace arex {

namespace {

void detect_available_editors() {
    Settings& settings_state = settings();
    settings_state.available_editors.clear();
#if defined(_WIN32)
    for (const EditorCandidate& candidate :
         windows_editor_candidates) {
#else
    for (const EditorCandidate& candidate :
         linux_editor_candidates) {
#endif
        if (kernels::ProcessKernel::probe_help(
                candidate.executable,
                candidate.help_argument
            )) {
            settings_state.available_editors.push_back(
                AvailableEditor{
                    .display_name =
                        std::string(candidate.display_name),
                    .executable =
                        std::string(candidate.executable)
                }
            );
        }
    }
}

} // namespace

MenuApp::MenuApp()
    : _actions(
          _navigator.canvas(),
          _navigator.keyboard_kernel(),
          _navigator.scanner(),
          _navigator.fs_manager(),
          _navigator.current_dir(),
          _navigator.scanned_items(),
          _navigator.selected_index(),
          _navigator.render_state(),
          _navigator.canvas().terminal_input_renderer()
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

    detect_available_editors();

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

        if (_mode == MenuMode::TerminalInput) {
            const std::optional<char> input_character =
                _navigator.keyboard_kernel().read_char_nonblocking();
            if (input_character.has_value()) {
                TerminalInputEvent input_event =
                    TerminalInputEvent::Handled;
                const char character = *input_character;
                if (character == '\n' || character == '\r') {
                    input_event =
                        _navigator.canvas()
                            .terminal_input_renderer()
                            .handle_key(kernels::KeyCode::Enter);
                } else if (character == '\x1b') {
                    input_event =
                        _navigator.canvas()
                            .terminal_input_renderer()
                            .handle_key(kernels::KeyCode::Escape);
                } else if (character ==
                           kernels::terminal_input_left_arrow) {
                    input_event =
                        _navigator.canvas()
                            .terminal_input_renderer()
                            .handle_key(kernels::KeyCode::Left);
                } else if (character == 127 ||
                           character == '\b') {
                    input_event =
                        _navigator.canvas()
                            .terminal_input_renderer()
                            .handle_key(kernels::KeyCode::Backspace);
                } else {
                    _navigator.canvas()
                        .terminal_input_renderer()
                        .append_character(character);
                }

                if (input_event ==
                    TerminalInputEvent::Submitted) {
                    _navigator.render_state()
                        .terminal_input_visible = false;
                    _actions.close(false);
                    _navigator.refresh();
                    _mode = MenuMode::Navigation;
                    should_render = true;
                } else if (input_event ==
                           TerminalInputEvent::Cancelled) {
                    _navigator.render_state()
                        .terminal_input_visible = false;
                    _mode = _terminal_input_return_mode;
                    should_render = true;
                } else {
                    should_render = true;
                }
            } else {
                std::this_thread::sleep_for(
                    std::chrono::milliseconds(1)
                );
            }
        } else {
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
                    event.type == MenuEventType::OpenNewFileInput
                ) {
                    _actions.start_new_file();
                    if (_navigator.canvas()
                            .terminal_input_renderer()
                            .is_active()) {
                        _terminal_input_return_mode =
                            MenuMode::Navigation;
                        _navigator.render_state()
                            .terminal_input_visible = true;
                        _mode = MenuMode::TerminalInput;
                    }
                    should_render = true;
                } else if (
                    event.type ==
                    MenuEventType::OpenNewDirectoryInput
                ) {
                    _actions.start_new_directory();
                    if (_navigator.canvas()
                            .terminal_input_renderer()
                            .is_active()) {
                        _terminal_input_return_mode =
                            MenuMode::Navigation;
                        _navigator.render_state()
                            .terminal_input_visible = true;
                        _mode = MenuMode::TerminalInput;
                    }
                    should_render = true;
                } else if (
                    event.type ==
                    MenuEventType::OpenDeleteFileInput
                ) {
                    _actions.start_delete_file(event.target);
                    if (_navigator.canvas()
                            .terminal_input_renderer()
                            .is_active()) {
                        _terminal_input_return_mode =
                            MenuMode::Navigation;
                        _navigator.render_state()
                            .terminal_input_visible = true;
                        _mode = MenuMode::TerminalInput;
                    }
                    should_render = true;
                } else if (
                    event.type ==
                    MenuEventType::OpenDeleteDirectoryInput
                ) {
                    _actions.start_delete_directory(event.target);
                    if (_navigator.canvas()
                            .terminal_input_renderer()
                            .is_active()) {
                        _terminal_input_return_mode =
                            MenuMode::Navigation;
                        _navigator.render_state()
                            .terminal_input_visible = true;
                        _mode = MenuMode::TerminalInput;
                    }
                    should_render = true;
                } else if (
                    event.type ==
                    MenuEventType::OpenDirectoryActions
                ) {
                    _actions.open_directory(event.target);
                    _mode = MenuMode::DirectoryActions;
                    should_render = true;
                } else if (
                    event.type ==
                    MenuEventType::OpenTerminalInput
                ) {
                    _terminal_input_return_mode = _mode;
                    _navigator.render_state()
                        .terminal_input_visible = true;
                    _mode = MenuMode::TerminalInput;
                    should_render = true;
                } else if (
                    event.type == MenuEventType::CloseActions
                ) {
                    _navigator.render_state()
                        .terminal_input_visible = false;
                    _navigator.refresh();
                    _mode = MenuMode::Navigation;
                    should_render = true;
                } else if (
                    event.type == MenuEventType::OpenOptions
                ) {
                    _options.open();
                    _mode = MenuMode::Options;
                    should_render = true;
                } else if (
                    event.type == MenuEventType::CloseOptions
                ) {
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
