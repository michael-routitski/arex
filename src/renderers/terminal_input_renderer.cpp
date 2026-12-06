#include <arex/renderers/terminal_input_renderer.hpp>

#include <algorithm>

namespace arex {

namespace {

std::size_t utf8_prefix_size(
    std::string_view text,
    std::size_t terminal_cols
) noexcept {
    std::size_t byte_index = 0;
    std::size_t character_count = 0;
    while (byte_index < text.size() &&
           character_count < terminal_cols) {
        const unsigned char first =
            static_cast<unsigned char>(text[byte_index]);
        std::size_t character_size = 1;
        if ((first & 0xF8U) == 0xF0U) {
            character_size = 4;
        } else if ((first & 0xF0U) == 0xE0U) {
            character_size = 3;
        } else if ((first & 0xE0U) == 0xC0U) {
            character_size = 2;
        }
        if (character_size >
            text.size() - byte_index) {
            break;
        }
        byte_index += character_size;
        ++character_count;
    }
    return byte_index;
}

std::size_t utf8_character_count(
    std::string_view text
) noexcept {
    std::size_t byte_index = 0;
    std::size_t character_count = 0;
    while (byte_index < text.size()) {
        const unsigned char first =
            static_cast<unsigned char>(text[byte_index]);
        std::size_t character_size = 1;
        if ((first & 0xF8U) == 0xF0U) {
            character_size = 4;
        } else if ((first & 0xF0U) == 0xE0U) {
            character_size = 3;
        } else if ((first & 0xE0U) == 0xC0U) {
            character_size = 2;
        }
        if (character_size >
            text.size() - byte_index) {
            break;
        }
        byte_index += character_size;
        ++character_count;
    }
    return character_count;
}

} // namespace

void TerminalInputRenderer::get_input(
    std::string_view prompt,
    TerminalInputCallback callback
) {
    get_input(
        prompt,
        std::move(callback),
        kernels::TerminalForeground::Default
    );
}

void TerminalInputRenderer::get_input(
    std::string_view prompt,
    TerminalInputCallback callback,
    kernels::TerminalForeground prompt_foreground
) {
    _prompt.assign(prompt);
    _error_message.clear();
    _input_text.clear();
    _callback = std::move(callback);
    _prompt_foreground = prompt_foreground;
    _active = true;
}

void TerminalInputRenderer::show_error(
    std::string_view error_message
) {
    _error_message.assign(error_message);
}

void TerminalInputRenderer::append_character(char character) {
    if (!_active) {
        return;
    }
    const unsigned char byte =
        static_cast<unsigned char>(character);
    if (byte < 32 || byte == 127) {
        return;
    }
    _input_text.push_back(character);
}

TerminalInputEvent TerminalInputRenderer::handle_key(
    kernels::KeyCode key
) {
    if (!_active) {
        return TerminalInputEvent::Handled;
    }

    if (key == kernels::KeyCode::Backspace) {
        erase_last_character();
        return TerminalInputEvent::Handled;
    }
    if (key == kernels::KeyCode::Escape ||
        key == kernels::KeyCode::Left) {
        close();
        return TerminalInputEvent::Cancelled;
    }
    if (key != kernels::KeyCode::Enter) {
        return TerminalInputEvent::Handled;
    }

    if (_callback &&
        _callback(std::string_view(_input_text))) {
        close();
        return TerminalInputEvent::Submitted;
    }
    return TerminalInputEvent::Handled;
}

void TerminalInputRenderer::close() noexcept {
    _active = false;
    _prompt.clear();
    _error_message.clear();
    _input_text.clear();
    _callback = {};
    _prompt_foreground =
        kernels::TerminalForeground::Default;
}

bool TerminalInputRenderer::is_active() const noexcept {
    return _active;
}

std::string_view TerminalInputRenderer::prompt() const noexcept {
    return _prompt;
}

std::string_view TerminalInputRenderer::error_message() const noexcept {
    return _error_message;
}

std::string_view TerminalInputRenderer::input_text() const noexcept {
    return _input_text;
}

kernels::TerminalForeground
TerminalInputRenderer::prompt_foreground() const noexcept {
    return _prompt_foreground;
}

void TerminalInputRenderer::erase_last_character() {
    if (_input_text.empty()) {
        return;
    }

    std::size_t erase_from = _input_text.size() - 1;
    while (erase_from > 0 &&
           static_cast<unsigned char>(_input_text[erase_from]) >=
               0x80 &&
           static_cast<unsigned char>(_input_text[erase_from]) <=
               0xBF) {
        --erase_from;
    }
    _input_text.erase(erase_from);
}

std::size_t TerminalInputRenderer::render(
    TerminalLineBuffer& buffer,
    std::size_t terminal_cols
) noexcept {
    if (!_active || terminal_cols == 0) {
        return 0;
    }

    const std::string_view first_line =
        _error_message.empty()
            ? std::string_view(_prompt)
            : std::string_view(_error_message);
    const std::size_t first_size =
        utf8_prefix_size(first_line, terminal_cols);

    kernels::TerminalLine status_line;
    if (!_error_message.empty()) {
        status_line.segments[0] = kernels::TerminalTextSegment{
            .text = first_line.substr(0, first_size),
            .style = kernels::TerminalStyle::Bold,
            .foreground = kernels::TerminalForeground::Red
        };
    } else {
        status_line.segments[0] = kernels::TerminalTextSegment{
            .text = first_line.substr(0, first_size),
            .style = _prompt_foreground ==
                    kernels::TerminalForeground::Yellow
                ? kernels::TerminalStyle::Bold
                : kernels::TerminalStyle::Normal,
            .foreground = _prompt_foreground
        };
    }
    status_line.segment_count = first_size == 0 ? 0 : 1;

    const std::size_t input_size =
        utf8_prefix_size(_input_text, terminal_cols);
    kernels::TerminalLine input_line;
    input_line.segments[0] = kernels::TerminalTextSegment{
        .text = std::string_view(
            _input_text.data(),
            input_size
        ),
        .style = kernels::TerminalStyle::Normal,
        .foreground = kernels::TerminalForeground::Default
    };
    input_line.segment_count = input_size == 0 ? 0 : 1;
    input_line.cursor = true;
    input_line.cursor_column =
        utf8_character_count(
            std::string_view(
                _input_text.data(),
                input_size
            )
        );

    if (!buffer.append(status_line)) {
        return 0;
    }
    if (!buffer.append(input_line)) {
        return 1;
    }
    return 2;
}

} // namespace arex
