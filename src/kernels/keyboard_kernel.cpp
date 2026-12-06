#include <arex/kernels/keyboard_kernel.hpp>

#include <array>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <fcntl.h>
#include <unistd.h>

namespace arex::kernels {

KeyboardKernel::KeyboardKernel() {
    enable_raw_mode();
}

KeyboardKernel::~KeyboardKernel() {
    disable_raw_mode();
}

void KeyboardKernel::enable_raw_mode() {
    if (_raw_mode_enabled) return;

    if (tcgetattr(STDIN_FILENO, &_original_termios) == -1) {
        return;
    }

    struct termios raw = _original_termios;

    raw.c_iflag &= static_cast<tcflag_t>(~(BRKINT | ICRNL | INPCK | ISTRIP | IXON));
    raw.c_oflag |= static_cast<tcflag_t>(ONLCR);
    raw.c_cflag |= static_cast<tcflag_t>(CS8);
    raw.c_lflag &= static_cast<tcflag_t>(~(ECHO | ICANON | IEXTEN | ISIG));

    raw.c_cc[VMIN]  = 0;
    raw.c_cc[VTIME] = 0;

    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) == 0) {
        _raw_mode_enabled = true;
    }
}

void KeyboardKernel::disable_raw_mode() {
    if (_raw_mode_enabled) {
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &_original_termios);
        _raw_mode_enabled = false;
    }
}

KeyCode KeyboardKernel::read_key_nonblocking() {
    char ch = 0;
    auto bytes_read = ::read(STDIN_FILENO, &ch, 1);

    if (bytes_read <= 0) {
        return KeyCode::None;
    }

    switch (ch) {
        case 'w':
        case 'k': return KeyCode::Up;
        case 's':
        case 'j': return KeyCode::Down;
        case 'a':
        case 'h': return KeyCode::Left;
        case 'd':
        case 'l': return KeyCode::Right;
        case 'g': return KeyCode::Home;
        case 'G': return KeyCode::End;
        case 'q': return KeyCode::Escape;
        case '\n':
        case '\r': return KeyCode::Enter;
        case 127:
        case '\b': return KeyCode::Backspace;
        case '1': return KeyCode::One;
        case '2': return KeyCode::Two;
        case '3': return KeyCode::Three;
        case '4': return KeyCode::Four;
        case '5': return KeyCode::Five;
        case '6': return KeyCode::Six;
        case '7': return KeyCode::Seven;
        case '8': return KeyCode::Eight;
        case '\\': return KeyCode::Backslash;
        default: break;
    }

    if (ch == '\x1b') {
        char seq[2];
        ::usleep(1000);

        if (::read(STDIN_FILENO, &seq[0], 1) <= 0) return KeyCode::Escape;
        if (::read(STDIN_FILENO, &seq[1], 1) <= 0) return KeyCode::Escape;

        if (seq[0] == '[') {
            switch (seq[1]) {
                case 'A': return KeyCode::Up;
                case 'B': return KeyCode::Down;
                case 'C': return KeyCode::Right;
                case 'D': return KeyCode::Left;
                case 'H': return KeyCode::Home;
                case 'F': return KeyCode::End;
                case '2': {
                    char third = 0;
                    if (::read(STDIN_FILENO, &third, 1) <= 0) {
                        return KeyCode::Escape;
                    }
                    if (third == '~') {
                        return KeyCode::Insert;
                    }
                    if (third == ';') {
                        char modifier = 0;
                        char final = 0;
                        if (::read(STDIN_FILENO, &modifier, 1) <= 0 ||
                            ::read(STDIN_FILENO, &final, 1) <= 0) {
                            return KeyCode::Escape;
                        }
                        if (modifier == '2' &&
                            final == '~') {
                            return KeyCode::ShiftInsert;
                        }
                    }
                    return KeyCode::Escape;
                }
                case '3': {
                    char third = 0;
                    if (::read(STDIN_FILENO, &third, 1) <= 0) {
                        return KeyCode::Escape;
                    }
                    return third == '~'
                        ? KeyCode::Delete
                        : KeyCode::Escape;
                }
                case '5':
                case '6': {
                    char third = 0;
                    if (::read(STDIN_FILENO, &third, 1) <= 0) {
                        return KeyCode::Escape;
                    }
                    if (third == '~') {
                        return seq[1] == '5'
                            ? KeyCode::PageUp
                            : KeyCode::PageDown;
                    }
                    return KeyCode::Escape;
                }
                default: break;
            }
        }
        return KeyCode::Escape;
    }

    return KeyCode::Unknown;
}

KeyCode KeyboardKernel::read_key_blocking() {
    while (true) {
        if (const auto key = read_key_nonblocking(); key != KeyCode::None) {
            return key;
        }
        ::usleep(1000);
    }
}

std::optional<char> KeyboardKernel::read_char_nonblocking() {
    char ch = 0;
    const auto bytes_read = ::read(STDIN_FILENO, &ch, 1);
    if (bytes_read <= 0) {
        return std::nullopt;
    }
    if (ch == '\x1b') {
        char sequence[2]{};
        ::usleep(1000);
        if (::read(STDIN_FILENO, &sequence[0], 1) <= 0) {
            return ch;
        }
        if (::read(STDIN_FILENO, &sequence[1], 1) <= 0) {
            return ch;
        }
        if (sequence[0] == '[' &&
            sequence[1] == 'D') {
            return terminal_input_left_arrow;
        }
    }
    return ch;
}

} // namespace arex::kernels
