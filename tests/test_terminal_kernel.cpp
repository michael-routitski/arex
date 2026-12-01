#include <arex/kernels/terminal_kernel.hpp>
#include <arex/terminal_constants.hpp>

#include <array>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <utility>

#if !defined(_WIN32)
#include <fcntl.h>
#include <unistd.h>
#endif

int main() {
#if defined(_WIN32)
    std::cout << "Terminal kernel output capture is not implemented on Windows\n";
    return 0;
#else
    static constexpr std::string_view filename = ".gitignore_global";
    static constexpr std::string_view dirname = "logs";
    static constexpr std::string_view action = "Dir Actions ...";
    static constexpr std::string_view dimmer_action = "More Actions ...";
    static constexpr std::string_view copy_path =
        "Copy /very/long/project/path/with/a/really/long/directory/structure/filename.txt";
    static constexpr std::string_view preview =
        "preview-line-that-is-deliberately-longer-than-the-available-80-column-preview-width-and-must-not-wrap";

    const arex::kernels::TerminalLine lines_data[] = {
        {
            .segments = {
                arex::kernels::TerminalTextSegment{
                    .text = arex::terminal_constants::FILENAME_LABEL,
                    .style = arex::kernels::TerminalStyle::Normal,
                    .foreground = arex::kernels::TerminalForeground::Green
                },
                arex::kernels::TerminalTextSegment{
                    .text = filename,
                    .style = arex::kernels::TerminalStyle::Normal,
                    .foreground = arex::kernels::TerminalForeground::Green
                }
            },
            .segment_count = 2,
            .selected = false
        },
        {
            .segments = {
                arex::kernels::TerminalTextSegment{
                    .text = arex::terminal_constants::DIRNAME_LABEL,
                    .style = arex::kernels::TerminalStyle::Dim,
                    .foreground = arex::kernels::TerminalForeground::Cyan
                },
                arex::kernels::TerminalTextSegment{
                    .text = dirname,
                    .style = arex::kernels::TerminalStyle::Dim,
                    .foreground = arex::kernels::TerminalForeground::Cyan
                },
                arex::kernels::TerminalTextSegment{
                    .text = "/",
                    .style = arex::kernels::TerminalStyle::Dim,
                    .foreground = arex::kernels::TerminalForeground::Cyan
                }
            },
            .segment_count = 3,
            .selected = false
        },
        {
            .segments = {
                arex::kernels::TerminalTextSegment{
                    .text = arex::terminal_constants::ACTION_LABEL,
                    .style = arex::kernels::TerminalStyle::Bold,
                    .foreground = arex::kernels::TerminalForeground::Yellow
                },
                arex::kernels::TerminalTextSegment{
                    .text = action,
                    .style = arex::kernels::TerminalStyle::Bold,
                    .foreground = arex::kernels::TerminalForeground::Yellow
                }
            },
            .segment_count = 2,
            .selected = true
        },
        {
            .segments = {
                arex::kernels::TerminalTextSegment{
                    .text = arex::terminal_constants::ACTION_LABEL,
                    .style = arex::kernels::TerminalStyle::Dimmer,
                    .foreground = arex::kernels::TerminalForeground::Yellow
                },
                arex::kernels::TerminalTextSegment{
                    .text = dimmer_action,
                    .style = arex::kernels::TerminalStyle::Dimmer,
                    .foreground = arex::kernels::TerminalForeground::Yellow
                }
            },
            .segment_count = 2,
            .selected = false
        },
        {
            .segments = {
                arex::kernels::TerminalTextSegment{
                    .text = arex::terminal_constants::OPTIONS_ACTION_LABEL,
                    .style = arex::kernels::TerminalStyle::Bold,
                    .foreground = arex::kernels::TerminalForeground::Magenta
                },
                arex::kernels::TerminalTextSegment{
                    .text = "Options ...",
                    .style = arex::kernels::TerminalStyle::Bold,
                    .foreground = arex::kernels::TerminalForeground::Magenta
                }
            },
            .segment_count = 2,
            .selected = true
        },
        {
            .segments = {
                arex::kernels::TerminalTextSegment{
                    .text = arex::terminal_constants::ACTION_LABEL,
                    .style = arex::kernels::TerminalStyle::Normal,
                    .foreground = arex::kernels::TerminalForeground::Yellow
                },
                arex::kernels::TerminalTextSegment{
                    .text = copy_path,
                    .style = arex::kernels::TerminalStyle::Normal,
                    .foreground = arex::kernels::TerminalForeground::Yellow
                }
            },
            .segment_count = 2,
            .selected = false
        },
        {
            .segments = {
                arex::kernels::TerminalTextSegment{
                    .text = "┌─ Preview ",
                    .style = arex::kernels::TerminalStyle::Normal,
                    .foreground = arex::kernels::TerminalForeground::Default
                },
                arex::kernels::TerminalTextSegment{
                    .text = "─",
                    .style = arex::kernels::TerminalStyle::Normal,
                    .foreground = arex::kernels::TerminalForeground::Default,
                    .repeat_count = 68
                },
                arex::kernels::TerminalTextSegment{
                    .text = "┐",
                    .style = arex::kernels::TerminalStyle::Normal,
                    .foreground = arex::kernels::TerminalForeground::Default
                }
            },
            .segment_count = 3,
            .selected = false
        },
        {
            .segments = {
                arex::kernels::TerminalTextSegment{
                    .text = "│ ",
                    .style = arex::kernels::TerminalStyle::Normal,
                    .foreground = arex::kernels::TerminalForeground::Default
                },
                arex::kernels::TerminalTextSegment{
                    .text = preview,
                    .style = arex::kernels::TerminalStyle::Normal,
                    .foreground = arex::kernels::TerminalForeground::Default
                }
            },
            .segment_count = 2,
            .selected = false
        },
        {
            .segments = {
                arex::kernels::TerminalTextSegment{
                    .text = "└",
                    .style = arex::kernels::TerminalStyle::Normal,
                    .foreground = arex::kernels::TerminalForeground::Default
                },
                arex::kernels::TerminalTextSegment{
                    .text = "─",
                    .style = arex::kernels::TerminalStyle::Normal,
                    .foreground = arex::kernels::TerminalForeground::Default,
                    .repeat_count = 78
                },
                arex::kernels::TerminalTextSegment{
                    .text = "┘",
                    .style = arex::kernels::TerminalStyle::Normal,
                    .foreground = arex::kernels::TerminalForeground::Default
                }
            },
            .segment_count = 3,
            .selected = false
        }
    };

    char capture_path[] = "/tmp/arex-terminal-kernel-test-XXXXXX";
    const int capture_fd = ::mkstemp(capture_path);
    if (capture_fd < 0) {
        std::cerr << "Failed to create terminal kernel capture\n";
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

    arex::kernels::TerminalKernel kernel;
    kernel.enter_alternate_screen();
    kernel.enter_alternate_screen();

    arex::kernels::TerminalKernel moved_kernel(
        std::move(kernel)
    );
    moved_kernel.enter_alternate_screen();
    kernel.leave_alternate_screen();
    moved_kernel.leave_alternate_screen();
    moved_kernel.leave_alternate_screen();

    moved_kernel.write_frame(lines_data, 80);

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

    auto count_sequences =
        [&frame](std::string_view sequence) noexcept {
            std::size_t count = 0;
            std::size_t offset = 0;
            while ((offset = frame.find(sequence, offset)) !=
                   std::string::npos) {
                ++count;
                offset += sequence.size();
            }
            return count;
        };

    const bool lifecycle_format_valid =
        count_sequences(
            arex::kernels::terminal_constants::ANSI_ENTER_ALT_SCREEN
        ) == 1 &&
        count_sequences(
            arex::kernels::terminal_constants::ANSI_HIDE_CURSOR
        ) == 1 &&
        count_sequences(
            arex::kernels::terminal_constants::ANSI_SHOW_CURSOR
        ) == 1 &&
        count_sequences(
            arex::kernels::terminal_constants::ANSI_LEAVE_ALT_SCREEN
        ) == 1;
    const bool final_frame_row_has_no_newline =
        frame.size() >= 2 &&
        (frame.size() < 2 ||
         !(frame[frame.size() - 1] == '\n' &&
           frame[frame.size() - 2] == '\r'));

    if (!final_frame_row_has_no_newline ||
        !lifecycle_format_valid ||
        clean_frame.find("[FILE] .gitignore_global") == std::string::npos ||
        clean_frame.find("[DIR] logs/") == std::string::npos ||
        clean_frame.find("[>] Dir Actions ...") == std::string::npos ||
        clean_frame.find("[>] More Actions ...") == std::string::npos ||
        clean_frame.find("[>] Copy /very/") == std::string::npos ||
        clean_frame.find("[- ...] Options ...") == std::string::npos ||
        clean_frame.find("filename.txt") == std::string::npos ||
        clean_frame.find("preview-line-that-is") == std::string::npos ||
        clean_frame.find("┌─ Preview ") == std::string::npos ||
        clean_frame.find("┐") == std::string::npos ||
        clean_frame.find("└") == std::string::npos ||
        clean_frame.find("┘") == std::string::npos ||
        frame.find("\x1b[1m") == std::string::npos ||
        frame.find("\x1b[7m") != std::string::npos ||
        frame.find("\x1b[38;2;0;128;128m") == std::string::npos ||
        frame.find(
            arex::kernels::terminal_constants::ANSI_MAGENTA
        ) == std::string::npos ||
        frame.find("\x1b[38;2;96;96;0m") == std::string::npos) {
        std::cerr << frame;
        std::cerr << "Terminal kernel output does not match expected formatting\n";
        return 1;
    }

    return 0;
#endif
}
