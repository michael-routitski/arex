#ifndef AREX_KERNELS_KEYBOARD_KERNEL_HPP
#define AREX_KERNELS_KEYBOARD_KERNEL_HPP

#include <cstdint>
#include <optional>
#include <termios.h>

namespace arex::kernels {

inline constexpr char terminal_input_left_arrow = '\x04';

enum class KeyCode : std::uint8_t {
    None = 0,
    Up,
    Down,
    Left,
    Right,
    Enter,
    Escape,
    Backspace,
    Home,
    End,
    PageUp,
    PageDown,
    One,
    Two,
    Three,
    Four,
    Five,
    Six,
    Seven,
    Eight,
    Insert,
    ShiftInsert,
    Delete,
    Backslash,
    Unknown
};

class KeyboardKernel {
public:
    KeyboardKernel();
    ~KeyboardKernel();

    KeyboardKernel(const KeyboardKernel&) = delete;
    KeyboardKernel& operator=(const KeyboardKernel&) = delete;

    KeyboardKernel(KeyboardKernel&&) noexcept = default;
    KeyboardKernel& operator=(KeyboardKernel&&) noexcept = default;

    [[nodiscard]] KeyCode read_key_nonblocking();
    [[nodiscard]] KeyCode read_key_blocking();
    [[nodiscard]] std::optional<char> read_char_nonblocking();

private:
    void enable_raw_mode();
    void disable_raw_mode();

    struct termios _original_termios{};
    bool _raw_mode_enabled{false};
};

} // namespace arex::kernels

#endif // AREX_KERNELS_KEYBOARD_KERNEL_HPP
