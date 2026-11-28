#ifndef AREX_TERMINAL_LINE_BUFFER_HPP
#define AREX_TERMINAL_LINE_BUFFER_HPP

#include <arex/kernels/terminal_kernel.hpp>

#include <array>
#include <cstddef>
#include <span>
#include <utility>

namespace arex {

class TerminalLineBuffer {
public:
    static constexpr std::size_t capacity_value = 64;

    TerminalLineBuffer() = default;
    ~TerminalLineBuffer() = default;
    TerminalLineBuffer(const TerminalLineBuffer&) = default;
    TerminalLineBuffer& operator=(const TerminalLineBuffer&) = default;
    TerminalLineBuffer(TerminalLineBuffer&&) noexcept;
    TerminalLineBuffer& operator=(TerminalLineBuffer&&) noexcept;

    void reset() noexcept;
    [[nodiscard]] bool append(kernels::TerminalLine line) noexcept;
    [[nodiscard]] std::size_t size() const noexcept;
    [[nodiscard]] std::size_t capacity() const noexcept;
    [[nodiscard]] std::span<const kernels::TerminalLine> lines() const noexcept;

private:
    std::array<kernels::TerminalLine, capacity_value> _terminal_lines{};
    std::size_t _terminal_line_count{0};
};

} // namespace arex

#endif // AREX_TERMINAL_LINE_BUFFER_HPP
