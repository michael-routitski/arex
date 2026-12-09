#ifndef AREX_KERNELS_PROCESS_KERNEL_HPP
#define AREX_KERNELS_PROCESS_KERNEL_HPP

#include <cstddef>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace arex::kernels {

inline constexpr std::size_t process_extra_arg_capacity = 2;
inline constexpr std::size_t argv_null_terminator_count = 1;

struct CommandConfig {
    std::string name;
    std::string command;
    std::vector<std::string> args;
    bool redirect_output_to_null{true};
};

class ProcessKernel {
public:
    ProcessKernel() = default;
    ~ProcessKernel() = default;

    ProcessKernel(const ProcessKernel&) = delete;
    ProcessKernel& operator=(const ProcessKernel&) = delete;

    ProcessKernel(ProcessKernel&&) noexcept = default;
    ProcessKernel& operator=(ProcessKernel&&) noexcept = default;

    /// Spawns a background command asynchronously without blocking the TUI event loop.
    [[nodiscard]] static bool execute_detached(
        const CommandConfig& config,
        const std::filesystem::path& target_path
    );

    /// Spawns an interactive command in the foreground, inheriting stdio,
    /// and blocks until the child process completes.
    [[nodiscard]] static bool execute_foreground(
        const CommandConfig& config,
        const std::filesystem::path& target_path
    );
    [[nodiscard]] static bool probe_help(
        std::string_view command,
        std::string_view help_argument
    );
};

} // namespace arex::kernels

#endif // AREX_KERNELS_PROCESS_KERNEL_HPP
