#ifndef AREX_ACTIONS_COMMAND_HPP
#define AREX_ACTIONS_COMMAND_HPP

#include "action.hpp"

#include <arex/kernels/process_kernel.hpp>
#include <arex/kernels/terminal_kernel.hpp>
#include <arex/terminal_constants.hpp>

#include <new>
#include <string>
#include <string_view>

namespace arex {

inline bool execute_detached_command(
    ActionContext& context,
    const ActionItem& action
) {
    kernels::CommandConfig config{
        .name = action.label,
        .command = action.command,
        .args = action.args,
        .redirect_output_to_null = true
    };
    const bool launched = kernels::ProcessKernel::execute_detached(
        config,
        context.target
    );
    context.render_state.status_message = launched
        ? "[LAUNCHED] Opened: " + context.target.filename().string()
        : "[ERROR] Failed to open file.";
    return launched;
}

inline bool execute_foreground_command(
    ActionContext& context,
    const ActionItem& action
) {
    kernels::TerminalKernel terminal_kernel;
    context.canvas.leave_alternate_screen();
    context.keyboard_kernel.~KeyboardKernel();

    kernels::CommandConfig config{
        .name = action.label,
        .command = action.command,
        .args = action.args,
        .redirect_output_to_null = false
    };

    const std::string running_message = "Running: " + action.command;
    kernels::TerminalLine running_line{
        .segments = {
            kernels::TerminalTextSegment{
                .text = terminal_constants::INFO_PREFIX,
                .style = kernels::TerminalStyle::Dim,
                .foreground = kernels::TerminalForeground::Default
            },
            kernels::TerminalTextSegment{
                .text = running_message,
                .style = kernels::TerminalStyle::Dim,
                .foreground = kernels::TerminalForeground::Default
            }
        },
        .segment_count = 2,
        .selected = false
    };
    terminal_kernel.write_line(running_line);

    const bool success =
        kernels::ProcessKernel::execute_foreground(config, context.target);
    if (!success) {
        static constexpr std::string_view error_message = "Command failed";
        kernels::TerminalLine error_line{
            .segments = {
                kernels::TerminalTextSegment{
                    .text = terminal_constants::ERROR_LABEL,
                    .style = kernels::TerminalStyle::Bold,
                    .foreground = kernels::TerminalForeground::Red
                },
                kernels::TerminalTextSegment{
                    .text = error_message,
                    .style = kernels::TerminalStyle::Bold,
                    .foreground = kernels::TerminalForeground::Red
                }
            },
            .segment_count = 2,
            .selected = false
        };
        terminal_kernel.write_line(error_line);
    }

    new (&context.keyboard_kernel) kernels::KeyboardKernel();

    const kernels::TerminalLine blank_line{};
    terminal_kernel.write_line(blank_line);

    static constexpr std::string_view separator =
        "-------------------------------";
    kernels::TerminalLine separator_line{
        .segments = {
            kernels::TerminalTextSegment{
                .text = separator,
                .style = kernels::TerminalStyle::Normal,
                .foreground = kernels::TerminalForeground::Yellow
            }
        },
        .segment_count = 1,
        .selected = false
    };
    terminal_kernel.write_line(separator_line);

    static constexpr std::string_view prompt_before =
        "Press ";
    static constexpr std::string_view prompt_key = "any key";
    static constexpr std::string_view prompt_after =
        " to return to menu";
    kernels::TerminalLine prompt_line{
        .segments = {
            kernels::TerminalTextSegment{
                .text = prompt_before,
                .style = kernels::TerminalStyle::Normal,
                .foreground = kernels::TerminalForeground::Default
            },
            kernels::TerminalTextSegment{
                .text = prompt_key,
                .style = kernels::TerminalStyle::Bold,
                .foreground = kernels::TerminalForeground::Yellow
            },
            kernels::TerminalTextSegment{
                .text = prompt_after,
                .style = kernels::TerminalStyle::Normal,
                .foreground = kernels::TerminalForeground::Default
            }
        },
        .segment_count = 3,
        .selected = false
    };
    terminal_kernel.write_line(prompt_line);
    (void)context.keyboard_kernel.read_key_blocking();
    context.canvas.enter_alternate_screen();
    context.render_state.status_message =
        "[FINISHED] Exited action: " + action.label;
    return success;
}

} // namespace arex

#endif // AREX_ACTIONS_COMMAND_HPP
