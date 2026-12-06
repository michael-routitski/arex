#ifndef AREX_KERNELS_TERMINAL_KERNEL_HPP
#define AREX_KERNELS_TERMINAL_KERNEL_HPP

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <utility>

namespace arex::kernels {

inline constexpr std::size_t terminal_segment_capacity = 32;
inline constexpr std::size_t terminal_output_buffer_capacity = 8192;
inline constexpr std::size_t terminal_default_rows = 24;
inline constexpr std::size_t terminal_default_cols = 80;

enum class TerminalStyle : std::uint8_t {
    Normal = 0,
    Bold,
    Full,
    Medium,
    MediumBold,
    Dim,
    DimBold,
    Dimmer,
    DimmerBold
};

enum class TerminalForeground : std::uint8_t {
    Default = 0,
    Cyan,
    Green,
    Yellow,
    Magenta,
    Red
};

enum class TerminalBackground : std::uint8_t {
    Default = 0,
    DarkGrey,
    DarkBlue,
    DarkRed,
    Orange
};

struct TerminalTextSegment {
    std::string_view text{};
    TerminalStyle style{TerminalStyle::Normal};
    TerminalForeground foreground{TerminalForeground::Default};
    std::size_t repeat_count{1};
    TerminalBackground background{TerminalBackground::Default};
};

struct TerminalLine {
    std::array<
        TerminalTextSegment,
        terminal_segment_capacity
    > segments{};
    std::size_t segment_count{0};
    bool selected{false};
    TerminalBackground background{TerminalBackground::Default};
    bool cursor{false};
    std::size_t cursor_column{0};
};

struct TerminalSize {
    std::size_t rows{terminal_default_rows};
    std::size_t cols{terminal_default_cols};
};

namespace terminal_constants {
inline constexpr std::string_view ANSI_ENTER_ALT_SCREEN = "\x1b[?1049h";
inline constexpr std::string_view ANSI_LEAVE_ALT_SCREEN = "\x1b[?1049l";
inline constexpr std::string_view ANSI_CURSOR_HOME = "\x1b[H";
inline constexpr std::string_view ANSI_CLEAR_FROM_CURSOR = "\x1b[J";
inline constexpr std::string_view ANSI_HIDE_CURSOR = "\x1b[?25l";
inline constexpr std::string_view ANSI_SHOW_CURSOR = "\x1b[?25h";
inline constexpr std::string_view ANSI_CLEAR_LINE = "\x1b[K";
inline constexpr std::string_view ANSI_RESET = "\x1b[0m";
inline constexpr std::string_view ANSI_CURSOR_POSITION = "\x1b[";
inline constexpr std::string_view ANSI_BOLD = "\x1b[1m";
inline constexpr std::string_view ANSI_DIM = "\x1b[2m";
inline constexpr std::string_view ANSI_CYAN = "\x1b[36m";
inline constexpr std::string_view ANSI_GREEN = "\x1b[32m";
inline constexpr std::string_view ANSI_RED = "\x1b[31m";
inline constexpr std::string_view ANSI_YELLOW = "\x1b[33m";
inline constexpr std::string_view ANSI_MAGENTA = "\x1b[35m";
inline constexpr std::string_view ANSI_DARK_GREY_BACKGROUND =
    "\x1b[48;2;48;48;48m";
inline constexpr std::string_view ANSI_DARK_BLUE_BACKGROUND =
    "\x1b[48;2;24;48;96m";
inline constexpr std::string_view ANSI_DARK_RED_BACKGROUND =
    "\x1b[48;2;96;24;24m";
inline constexpr std::string_view ANSI_ORANGE_BACKGROUND =
    "\x1b[48;2;112;64;16m";
inline constexpr std::string_view ANSI_DIM_TEXT = "\x1b[38;2;144;144;144m";
inline constexpr std::string_view ANSI_MEDIUM_TEXT = "\x1b[38;2;176;176;176m";
inline constexpr std::string_view ANSI_DIMMER_TEXT = "\x1b[38;2;80;80;80m";
inline constexpr std::string_view ANSI_FULL_TEXT = "\x1b[38;2;255;255;255m";
inline constexpr std::string_view ANSI_DIM_GREEN = "\x1b[38;2;0;112;56m";
inline constexpr std::string_view ANSI_MEDIUM_GREEN = "\x1b[38;2;0;176;88m";
inline constexpr std::string_view ANSI_DIMMER_GREEN = "\x1b[38;2;0;56;28m";
inline constexpr std::string_view ANSI_DIM_CYAN = "\x1b[38;2;0;112;112m";
inline constexpr std::string_view ANSI_MEDIUM_CYAN = "\x1b[38;2;0;176;176m";
inline constexpr std::string_view ANSI_DIMMER_CYAN = "\x1b[38;2;0;56;56m";
inline constexpr std::string_view ANSI_DIM_YELLOW = "\x1b[38;2;144;144;0m";
inline constexpr std::string_view ANSI_MEDIUM_YELLOW = "\x1b[38;2;176;176;0m";
inline constexpr std::string_view ANSI_DIMMER_YELLOW = "\x1b[38;2;80;80;0m";
inline constexpr std::string_view ANSI_MEDIUM_MAGENTA =
    "\x1b[38;2;176;0;176m";
inline constexpr std::string_view ANSI_MEDIUM_RED =
    "\x1b[38;2;176;0;0m";

} // namespace terminal_constants

class TerminalKernel {
public:
    TerminalKernel() = default;
    ~TerminalKernel() noexcept;

    TerminalKernel(const TerminalKernel&) = delete;
    TerminalKernel& operator=(const TerminalKernel&) = delete;
    TerminalKernel(TerminalKernel&&) noexcept;
    TerminalKernel& operator=(TerminalKernel&&) noexcept;

    [[nodiscard]] static TerminalSize get_terminal_size();
    void enter_alternate_screen();
    void leave_alternate_screen();
    void write_frame(std::span<const TerminalLine> lines, std::size_t terminal_cols);
    void write_line(const TerminalLine& line);

private:
    void append_output(std::string_view contents);
    void append_output(const char* contents, std::size_t size);
    void append_cursor_position(
        std::size_t row,
        std::size_t column
    );
    void append_segment(
        const TerminalTextSegment& segment,
        TerminalBackground background
    );
    void flush_output();

    std::array<
        char,
        terminal_output_buffer_capacity
    > _output_buffer{};
    std::size_t _output_size{0};
    bool _in_alternate_screen{false};
    bool _cursor_visible{true};
};

} // namespace arex::kernels

#endif // AREX_KERNELS_TERMINAL_KERNEL_HPP
