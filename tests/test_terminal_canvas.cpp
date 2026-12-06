#include <arex/terminal_canvas.hpp>
#include <arex/terminal_constants.hpp>

#include <algorithm>
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

#if !defined(_WIN32)
#include <fcntl.h>
#include <unistd.h>
#endif

int main() {
#if defined(_WIN32)
    std::cout << "Terminal canvas output capture is not implemented on Windows\n";
    return 0;
#else
    arex::TerminalCanvas layout_canvas;
    arex::RenderState layout_state;
    const arex::TerminalLayout preview_layout =
        layout_canvas.calculate_layout(layout_state);
    assert(preview_layout.preview_rows > 0);

    layout_state.options.set(arex::OptionIndex::Preview, false);
    const arex::TerminalLayout hidden_preview_layout =
        layout_canvas.calculate_layout(layout_state);
    assert(hidden_preview_layout.preview_rows == 0);
    assert(hidden_preview_layout.menu_rows >
           preview_layout.menu_rows);

    layout_state.options.set(arex::OptionIndex::Preview, true);
    layout_state.options_menu_visible = true;
    layout_state.status_message =
        "[Options] Left/Esc to close, Right/Enter to toggle";
    const arex::TerminalLayout options_layout =
        layout_canvas.calculate_layout(layout_state);
    assert(options_layout.options_header_rows == 2);
    assert(options_layout.status_rows == 0);

    layout_state.preview_zoom = true;
    layout_state.preview_zoom_path =
        "/tmp/project/preview.txt";
    const arex::TerminalLayout zoom_layout =
        layout_canvas.calculate_layout(layout_state);
    assert(zoom_layout.preview_rows > 0);
    assert(zoom_layout.options_header_rows == 1);
    assert(zoom_layout.preview_rows ==
           std::min(
               zoom_layout.terminal.rows > 1
                   ? zoom_layout.terminal.rows - 1
                   : std::size_t{0},
               arex::TerminalLineBuffer::capacity_value - 1
           ));
    assert(zoom_layout.menu_rows == 0);
    assert(zoom_layout.location_header_rows == 0);

    char capture_path[] = "/tmp/arex-terminal-canvas-test-XXXXXX";
    const int capture_fd = ::mkstemp(capture_path);
    if (capture_fd < 0) {
        std::cerr << "Failed to create terminal canvas capture\n";
        return 1;
    }

    const int saved_stdout = ::dup(STDOUT_FILENO);
    if (saved_stdout < 0) {
        ::close(capture_fd);
        ::unlink(capture_path);
        std::cerr << "Failed to duplicate stdout\n";
        return 1;
    }

    if (::dup2(capture_fd, STDOUT_FILENO) < 0) {
        ::close(saved_stdout);
        ::close(capture_fd);
        ::unlink(capture_path);
        std::cerr << "Failed to redirect stdout\n";
        return 1;
    }

    arex::TerminalCanvas canvas;
    arex::RenderState state;
    state.current_path = "/tmp/arex";
    state.preview_overflow = true;
    for (std::size_t i = 0; i < 10; ++i) {
        state.preview_lines.push_back("preview-" + std::to_string(i));
    }
    state.preview_lines[0] =
        "preview-0-this-line-is-deliberately-longer-than-the-preview-pane-and-must-be-truncated-without-wrapping";
    state.menu_items.reserve(30);
    state.menu_items.push_back(
        {.name = ".gitignore_global", .kind = arex::ItemKind::File}
    );
    state.menu_items.push_back(
        {.name = "sync-excludes.sh", .kind = arex::ItemKind::File}
    );
    state.menu_items.push_back(
        {.name = "logs", .kind = arex::ItemKind::Directory}
    );
    for (std::size_t i = 0; i < 26; ++i) {
        state.menu_items.push_back(
            {.name = "item-" + std::to_string(i), .kind = arex::ItemKind::File}
        );
    }
    state.menu_items.push_back(
        {
            .name = "Dir Actions ...",
            .kind = arex::ItemKind::Action,
            .file_size = 0,
            .action_label = arex::terminal_constants::ROOT_ACTION_LABEL
        }
    );
    state.selected_index = 11;
    canvas.render(state);

    if (::dup2(saved_stdout, STDOUT_FILENO) < 0) {
        ::close(saved_stdout);
        ::close(capture_fd);
        ::unlink(capture_path);
        std::cerr << "Failed to restore stdout\n";
        return 1;
    }
    ::close(saved_stdout);
    ::close(capture_fd);

    std::ifstream capture(capture_path);
    const std::string frame(
        (std::istreambuf_iterator<char>(capture)),
        std::istreambuf_iterator<char>()
    );
    ::unlink(capture_path);

    std::string clean_frame;
    clean_frame.reserve(frame.size());
    for (std::size_t i = 0; i < frame.size(); ++i) {
        if (frame[i] == '\x1b' && i + 1 < frame.size() &&
            frame[i + 1] == '[') {
            i += 2;
            while (i < frame.size() &&
                   (frame[i] < '@' || frame[i] > '~')) {
                ++i;
            }
            continue;
        }
        clean_frame.push_back(frame[i]);
    }

    const bool viewport_format_valid =
        clean_frame.find(".gitignore_global") == std::string::npos &&
        clean_frame.find("F item-8") != std::string::npos &&
        clean_frame.find("F item-12") == std::string::npos &&
        clean_frame.find("F  ") == std::string::npos;
    const bool header_format_valid =
        clean_frame.find("[1] Size") != std::string::npos &&
        clean_frame.find("[1] Size") <
            clean_frame.find("┌─ Preview ") &&
        clean_frame.find("[Current DIR] /tmp/arex") != std::string::npos &&
        clean_frame.find("└") <
            clean_frame.find("[Current DIR] /tmp/arex") &&
        clean_frame.find("[Current DIR] /tmp/arex") <
            clean_frame.find("F item-8") &&
        clean_frame.find("ATTR") != std::string_view::npos &&
        clean_frame.find("CREATED") != std::string_view::npos &&
        clean_frame.find("UPDATED") != std::string_view::npos &&
        clean_frame.find("NAME") != std::string_view::npos;
    const bool preview_height_valid =
        clean_frame.find("preview-0") != std::string::npos &&
        clean_frame.find("preview-5") != std::string::npos &&
        clean_frame.find("preview-6") == std::string::npos &&
        clean_frame.find("j/k: move") == std::string::npos &&
        clean_frame.find("wrapping") == std::string::npos &&
        clean_frame.find("┌─ Preview ") != std::string::npos &&
        clean_frame.find("┐") != std::string::npos &&
        clean_frame.find("└") != std::string::npos &&
        clean_frame.find("┘") != std::string::npos &&
        frame.find(
            arex::kernels::terminal_constants::ANSI_MEDIUM_TEXT
        ) != std::string::npos &&
        frame.find(
            arex::kernels::terminal_constants::ANSI_DIMMER_TEXT
        ) != std::string::npos;
    const bool selection_format_valid =
        frame.find("\x1b[1m") != std::string::npos &&
        frame.find("\x1b[7m") == std::string::npos &&
        frame.find(
            arex::kernels::terminal_constants::ANSI_GREEN
        ) != std::string::npos &&
        frame.find(
            arex::kernels::terminal_constants::ANSI_BOLD
        ) != std::string::npos;
    const bool final_frame_row_has_no_newline =
        frame.size() >= 2 &&
        !(frame[frame.size() - 1] == '\n' &&
          frame[frame.size() - 2] == '\r');

    if (!header_format_valid ||
        !viewport_format_valid ||
        !preview_height_valid ||
        !selection_format_valid ||
        !final_frame_row_has_no_newline) {
        std::cerr << "Terminal menu item labels do not match the expected format\n";
        return 1;
    }

    return 0;
#endif
}
