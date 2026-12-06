#ifndef AREX_RENDERERS_TERMINAL_INPUT_RENDERER_HPP
#define AREX_RENDERERS_TERMINAL_INPUT_RENDERER_HPP

#include <arex/kernels/keyboard_kernel.hpp>
#include <arex/terminal_line_buffer.hpp>

#include <cstddef>
#include <functional>
#include <string>
#include <string_view>

namespace arex {

enum class TerminalInputEvent : std::uint8_t {
    Handled = 0,
    Submitted,
    Cancelled
};

using TerminalInputCallback =
    std::function<bool(std::string_view name)>;

class TerminalInputRenderer {
public:
    void get_input(
        std::string_view prompt,
        TerminalInputCallback callback
    );
    void get_input(
        std::string_view prompt,
        TerminalInputCallback callback,
        kernels::TerminalForeground prompt_foreground
    );
    void show_error(std::string_view error_message);
    void append_character(char character);
    [[nodiscard]] TerminalInputEvent handle_key(
        kernels::KeyCode key
    );
    void close() noexcept;

    [[nodiscard]] bool is_active() const noexcept;
    [[nodiscard]] std::string_view prompt() const noexcept;
    [[nodiscard]] std::string_view error_message() const noexcept;
    [[nodiscard]] std::string_view input_text() const noexcept;
    [[nodiscard]] kernels::TerminalForeground
    prompt_foreground() const noexcept;

    [[nodiscard]] std::size_t render(
        TerminalLineBuffer& buffer,
        std::size_t terminal_cols
    ) noexcept;

private:
    void erase_last_character();

    std::string _prompt;
    std::string _error_message;
    std::string _input_text;
    TerminalInputCallback _callback{};
    kernels::TerminalForeground _prompt_foreground{
        kernels::TerminalForeground::Default
    };
    bool _active{false};
};

} // namespace arex

#endif // AREX_RENDERERS_TERMINAL_INPUT_RENDERER_HPP
