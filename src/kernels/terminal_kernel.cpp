#include <arex/kernels/terminal_kernel.hpp>

#include <algorithm>
#include <charconv>
#include <cstring>
#include <system_error>

#if defined(_WIN32)
    #include <io.h>
    #include <windows.h>
    #define AREX_WRITE(fd, buf, count) _write(fd, buf, static_cast<unsigned int>(count))
    #define STDOUT_FILENO 1
#else
    #include <sys/ioctl.h>
    #include <unistd.h>
    #define AREX_WRITE(fd, buf, count) write(fd, buf, count)
#endif

namespace arex::kernels {

TerminalKernel::~TerminalKernel() noexcept {
    leave_alternate_screen();
}

TerminalKernel::TerminalKernel(
    TerminalKernel&& other
) noexcept
    : _output_buffer(std::move(other._output_buffer)),
      _output_size(other._output_size),
      _in_alternate_screen(other._in_alternate_screen),
      _cursor_visible(other._cursor_visible) {
    other._output_size = 0;
    other._in_alternate_screen = false;
    other._cursor_visible = true;
}

TerminalKernel& TerminalKernel::operator=(
    TerminalKernel&& other
) noexcept {
    if (this != &other) {
        if (_in_alternate_screen) {
            leave_alternate_screen();
        }
        _output_buffer = std::move(other._output_buffer);
        _output_size = other._output_size;
        _in_alternate_screen = other._in_alternate_screen;
        _cursor_visible = other._cursor_visible;
        other._output_size = 0;
        other._in_alternate_screen = false;
        other._cursor_visible = true;
    }
    return *this;
}

TerminalSize TerminalKernel::get_terminal_size() {
    TerminalSize size;
#if !defined(_WIN32)
    struct winsize ws{};
    if (::ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 &&
        ws.ws_row > 0 &&
        ws.ws_col > 0) {
        size.rows = static_cast<std::size_t>(ws.ws_row);
        size.cols = static_cast<std::size_t>(ws.ws_col);
    }
#else
    CONSOLE_SCREEN_BUFFER_INFO csbi{};
    if (GetConsoleScreenBufferInfo(
            GetStdHandle(STD_OUTPUT_HANDLE),
            &csbi)) {
        size.rows = static_cast<std::size_t>(
            csbi.srWindow.Bottom - csbi.srWindow.Top + 1
        );
        size.cols = static_cast<std::size_t>(
            csbi.srWindow.Right - csbi.srWindow.Left + 1
        );
    }
#endif
    return size;
}

void TerminalKernel::append_output(std::string_view contents) {
    std::size_t offset = 0;
    while (offset < contents.size()) {
        if (_output_size == _output_buffer.size()) {
            flush_output();
        }

        const std::size_t remaining =
            _output_buffer.size() - _output_size;
        const std::size_t copy_count = std::min(
            contents.size() - offset,
            remaining
        );
        std::memcpy(
            _output_buffer.data() + _output_size,
            contents.data() + offset,
            copy_count
        );
        _output_size += copy_count;
        offset += copy_count;
    }
}

void TerminalKernel::append_output(
    const char* contents,
    std::size_t size
) {
    if (size != 0 && contents != nullptr) {
        append_output(std::string_view(contents, size));
    }
}

void TerminalKernel::append_segment(
    const TerminalTextSegment& segment,
    TerminalBackground background
) {
    append_output(terminal_constants::ANSI_RESET);
    const TerminalBackground effective_background =
        segment.background == TerminalBackground::Default
            ? background
            : segment.background;
    if (effective_background == TerminalBackground::DarkGrey) {
        append_output(
            terminal_constants::ANSI_DARK_GREY_BACKGROUND
        );
    } else if (effective_background ==
               TerminalBackground::DarkBlue) {
        append_output(
            terminal_constants::ANSI_DARK_BLUE_BACKGROUND
        );
    } else if (effective_background ==
               TerminalBackground::DarkRed) {
        append_output(
            terminal_constants::ANSI_DARK_RED_BACKGROUND
        );
    } else if (effective_background ==
               TerminalBackground::Orange) {
        append_output(
            terminal_constants::ANSI_ORANGE_BACKGROUND
        );
    }

    switch (segment.style) {
        case TerminalStyle::Bold:
        case TerminalStyle::MediumBold:
            append_output(terminal_constants::ANSI_BOLD);
            break;
        case TerminalStyle::Dim:
        case TerminalStyle::Dimmer:
            append_output(terminal_constants::ANSI_DIM);
            break;
        case TerminalStyle::DimBold:
        case TerminalStyle::DimmerBold:
            append_output(terminal_constants::ANSI_BOLD);
            append_output(terminal_constants::ANSI_DIM);
            break;
        case TerminalStyle::Full:
        case TerminalStyle::Medium:
        case TerminalStyle::Normal:
            break;
    }

    switch (segment.style) {
        case TerminalStyle::Full:
            if (segment.foreground ==
                TerminalForeground::Default) {
                append_output(
                    terminal_constants::ANSI_FULL_TEXT
                );
            } else {
                switch (segment.foreground) {
                    case TerminalForeground::Cyan:
                        append_output(
                            terminal_constants::ANSI_CYAN
                        );
                        break;
                    case TerminalForeground::Green:
                        append_output(
                            terminal_constants::ANSI_GREEN
                        );
                        break;
                    case TerminalForeground::Yellow:
                        append_output(
                            terminal_constants::ANSI_YELLOW
                        );
                        break;
                    case TerminalForeground::Magenta:
                        append_output(
                            terminal_constants::ANSI_MAGENTA
                        );
                        break;
                    case TerminalForeground::Red:
                        append_output(
                            terminal_constants::ANSI_RED
                        );
                        break;
                    case TerminalForeground::Default:
                        break;
                }
            }
            break;
        case TerminalStyle::Dim:
        case TerminalStyle::DimBold:
            switch (segment.foreground) {
                case TerminalForeground::Cyan:
                    append_output(
                        terminal_constants::ANSI_DIM_CYAN
                    );
                    break;
                case TerminalForeground::Green:
                    append_output(
                        terminal_constants::ANSI_DIM_GREEN
                    );
                    break;
                case TerminalForeground::Yellow:
                    append_output(
                        terminal_constants::ANSI_DIM_YELLOW
                    );
                    break;
                case TerminalForeground::Magenta:
                    append_output(
                        terminal_constants::ANSI_MAGENTA
                    );
                    break;
                case TerminalForeground::Red:
                    append_output(
                        terminal_constants::ANSI_RED
                    );
                    break;
                case TerminalForeground::Default:
                    append_output(
                        terminal_constants::ANSI_DIM_TEXT
                    );
                    break;
            }
            break;
        case TerminalStyle::Medium:
        case TerminalStyle::MediumBold:
            switch (segment.foreground) {
                case TerminalForeground::Cyan:
                    append_output(
                        terminal_constants::ANSI_MEDIUM_CYAN
                    );
                    break;
                case TerminalForeground::Green:
                    append_output(
                        terminal_constants::ANSI_MEDIUM_GREEN
                    );
                    break;
                case TerminalForeground::Yellow:
                    append_output(
                        terminal_constants::ANSI_MEDIUM_YELLOW
                    );
                    break;
                case TerminalForeground::Magenta:
                    append_output(
                        terminal_constants::ANSI_MEDIUM_MAGENTA
                    );
                    break;
                case TerminalForeground::Red:
                    append_output(
                        terminal_constants::ANSI_MEDIUM_RED
                    );
                    break;
                case TerminalForeground::Default:
                    append_output(
                        terminal_constants::ANSI_MEDIUM_TEXT
                    );
                    break;
            }
            break;
        case TerminalStyle::Dimmer:
        case TerminalStyle::DimmerBold:
            switch (segment.foreground) {
                case TerminalForeground::Cyan:
                    append_output(
                        terminal_constants::ANSI_DIMMER_CYAN
                    );
                    break;
                case TerminalForeground::Green:
                    append_output(
                        terminal_constants::ANSI_DIMMER_GREEN
                    );
                    break;
                case TerminalForeground::Yellow:
                    append_output(
                        terminal_constants::ANSI_DIMMER_YELLOW
                    );
                    break;
                case TerminalForeground::Magenta:
                    append_output(
                        terminal_constants::ANSI_MAGENTA
                    );
                    break;
                case TerminalForeground::Red:
                    append_output(
                        terminal_constants::ANSI_RED
                    );
                    break;
                case TerminalForeground::Default:
                    append_output(
                        terminal_constants::ANSI_DIMMER_TEXT
                    );
                    break;
            }
            break;
        case TerminalStyle::Bold:
        case TerminalStyle::Normal:
            switch (segment.foreground) {
                case TerminalForeground::Cyan:
                    append_output(
                        terminal_constants::ANSI_CYAN
                    );
                    break;
                case TerminalForeground::Green:
                    append_output(
                        terminal_constants::ANSI_GREEN
                    );
                    break;
                case TerminalForeground::Yellow:
                    append_output(
                        terminal_constants::ANSI_YELLOW
                    );
                    break;
                case TerminalForeground::Magenta:
                    append_output(
                        terminal_constants::ANSI_MAGENTA
                    );
                    break;
                case TerminalForeground::Red:
                    append_output(
                        terminal_constants::ANSI_RED
                    );
                    break;
                case TerminalForeground::Default:
                    break;
            }
            break;
    }

    const std::size_t repeat_count =
        segment.repeat_count;
    for (std::size_t i = 0; i < repeat_count; ++i) {
        append_output(segment.text);
    }
}

void TerminalKernel::flush_output() {
    if (_output_size == 0) {
        return;
    }

    std::size_t total_written = 0;
    while (total_written < _output_size) {
        const auto bytes = AREX_WRITE(
            STDOUT_FILENO,
            _output_buffer.data() + total_written,
            _output_size - total_written
        );
        if (bytes <= 0) {
            break;
        }
        total_written += static_cast<std::size_t>(bytes);
    }
    _output_size = 0;
}

void TerminalKernel::append_cursor_position(
    std::size_t row,
    std::size_t column
) {
    std::array<char, 16> row_text{};
    std::array<char, 16> column_text{};
    const auto row_result =
        std::to_chars(
            row_text.data(),
            row_text.data() + row_text.size(),
            row + 1
        );
    if (row_result.ec != std::errc{}) {
        return;
    }
    const auto column_result =
        std::to_chars(
            column_text.data(),
            column_text.data() + column_text.size(),
            column + 1
        );
    if (column_result.ec != std::errc{}) {
        return;
    }

    append_output(terminal_constants::ANSI_CURSOR_POSITION);
    append_output(
        row_text.data(),
        static_cast<std::size_t>(
            row_result.ptr - row_text.data()
        )
    );
    append_output(";");
    append_output(
        column_text.data(),
        static_cast<std::size_t>(
            column_result.ptr - column_text.data()
        )
    );
    append_output("H");
}

void TerminalKernel::enter_alternate_screen() {
    if (!_in_alternate_screen) {
        append_output(
            terminal_constants::ANSI_ENTER_ALT_SCREEN
        );
        append_output(
            terminal_constants::ANSI_HIDE_CURSOR
        );
        flush_output();
        _in_alternate_screen = true;
        _cursor_visible = false;
    }
}

void TerminalKernel::leave_alternate_screen() {
    if (_in_alternate_screen) {
        append_output(
            terminal_constants::ANSI_SHOW_CURSOR
        );
        append_output(
            terminal_constants::ANSI_LEAVE_ALT_SCREEN
        );
        flush_output();
        _in_alternate_screen = false;
        _cursor_visible = true;
    }
}

void TerminalKernel::write_line(
    const TerminalLine& line
) {
    for (std::size_t i = 0;
         i < line.segment_count &&
         i < line.segments.size();
         ++i) {
        append_segment(
            line.segments[i],
            line.background
        );
    }
    append_output(terminal_constants::ANSI_CLEAR_LINE);
    append_output(terminal_constants::ANSI_RESET);
    append_output("\r\n");
    flush_output();
}

void TerminalKernel::write_frame(
    std::span<const TerminalLine> lines,
    std::size_t terminal_cols
) {
    bool has_cursor = false;
    std::size_t cursor_row = 0;
    std::size_t cursor_column = 0;
    append_output(terminal_constants::ANSI_CURSOR_HOME);

    for (std::size_t line_index = 0;
         line_index < lines.size();
         ++line_index) {
        const TerminalLine& line = lines[line_index];
        if (line.cursor) {
            has_cursor = true;
            cursor_row = line_index;
            cursor_column =
                std::min(
                    line.cursor_column,
                    terminal_cols == 0
                        ? std::size_t{0}
                        : terminal_cols - 1
                );
        }
        if (line.segment_count == 0) {
            append_output(terminal_constants::ANSI_CLEAR_LINE);
            append_output(terminal_constants::ANSI_RESET);
            if (line_index + 1 < lines.size()) {
                append_output("\r\n");
            }
            continue;
        }

        for (std::size_t i = 0;
             i < line.segment_count &&
             i < line.segments.size();
             ++i) {
            append_segment(
                line.segments[i],
                line.background
            );
        }

        append_output(terminal_constants::ANSI_CLEAR_LINE);
        if (line_index + 1 < lines.size()) {
            append_output("\r\n");
        }
    }

    append_output(terminal_constants::ANSI_CLEAR_FROM_CURSOR);
    if (has_cursor) {
        append_cursor_position(
            cursor_row,
            cursor_column
        );
        if (!_cursor_visible) {
            append_output(terminal_constants::ANSI_SHOW_CURSOR);
            _cursor_visible = true;
        }
    } else if (_cursor_visible && _in_alternate_screen) {
        append_output(terminal_constants::ANSI_HIDE_CURSOR);
        _cursor_visible = false;
    }
    flush_output();
}

} // namespace arex::kernels
