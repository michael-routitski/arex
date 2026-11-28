#include <arex/terminal_line_buffer.hpp>

namespace arex {

TerminalLineBuffer::TerminalLineBuffer(
    TerminalLineBuffer&& other
) noexcept
    : _terminal_lines(std::move(other._terminal_lines)),
      _terminal_line_count(other._terminal_line_count) {
    other.reset();
}

TerminalLineBuffer& TerminalLineBuffer::operator=(
    TerminalLineBuffer&& other
) noexcept {
    if (this != &other) {
        _terminal_lines = std::move(other._terminal_lines);
        _terminal_line_count = other._terminal_line_count;
        other.reset();
    }
    return *this;
}

void TerminalLineBuffer::reset() noexcept {
    _terminal_line_count = 0;
    _terminal_lines = {};
}

bool TerminalLineBuffer::append(kernels::TerminalLine line) noexcept {
    if (_terminal_line_count >= _terminal_lines.size()) {
        return false;
    }

    _terminal_lines[_terminal_line_count] = line;
    ++_terminal_line_count;
    return true;
}

std::size_t TerminalLineBuffer::size() const noexcept {
    return _terminal_line_count;
}

std::size_t TerminalLineBuffer::capacity() const noexcept {
    return _terminal_lines.size();
}

std::span<const kernels::TerminalLine> TerminalLineBuffer::lines() const noexcept {
    return std::span<const kernels::TerminalLine>(
        _terminal_lines.data(),
        _terminal_line_count
    );
}

} // namespace arex
