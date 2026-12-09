#include <arex/kernels/process_kernel.hpp>

#include <cstdlib>
#include <chrono>
#include <cstring>
#include <csignal>
#include <ctime>
#include <string_view>
#include <vector>

#if defined(_WIN32)
    #include <windows.h>
#else
    #include <fcntl.h>
    #include <sys/types.h>
    #include <sys/wait.h>
    #include <unistd.h>
#endif

namespace arex::kernels {

namespace {

bool resolve_executable(std::string_view command) {
#if defined(_WIN32)
    char resolved_path[MAX_PATH]{};
    const DWORD resolved =
        SearchPathA(
            NULL,
            std::string(command).c_str(),
            NULL,
            sizeof(resolved_path),
            resolved_path,
            NULL
        );
    return resolved > 0 &&
        resolved < sizeof(resolved_path);
#else
    if (command.find('/') != std::string_view::npos) {
        return ::access(
            std::string(command).c_str(),
            X_OK
        ) == 0;
    }
    const char* path_value =
        std::getenv("PATH");
    if (path_value == nullptr) {
        return false;
    }
    std::string_view path(path_value);
    while (!path.empty()) {
        const std::size_t separator =
            path.find(':');
        const std::string_view directory =
            separator == std::string_view::npos
                ? path
                : path.substr(0, separator);
        std::string candidate(directory);
        if (!candidate.empty() &&
            candidate.back() != '/') {
            candidate.push_back('/');
        }
        candidate.append(command);
        if (::access(candidate.c_str(), X_OK) == 0) {
            return true;
        }
        if (separator == std::string_view::npos) {
            break;
        }
        path.remove_prefix(
            separator + 1
        );
    }
    return false;
#endif
}

} // namespace

bool ProcessKernel::probe_help(
    std::string_view command,
    std::string_view help_argument
) {
    if (command.empty()) {
        return false;
    }
    if (!resolve_executable(command)) {
        return false;
    }
    const std::string command_string(command);
    const std::string argument_string(help_argument);

#if defined(_WIN32)
    std::string command_line =
        "\"" + command_string + "\"";
    if (!argument_string.empty()) {
        command_line += " \"" + argument_string + "\"";
    }

    STARTUPINFOA startup_info{};
    PROCESS_INFORMATION process_info{};
    startup_info.cb = sizeof(startup_info);
    const BOOL success = CreateProcessA(
        NULL,
        command_line.data(),
        NULL,
        NULL,
        FALSE,
        CREATE_NO_WINDOW,
        NULL,
        NULL,
        &startup_info,
        &process_info
    );
    if (!success) {
        return false;
    }

    const DWORD wait_result =
        WaitForSingleObject(
            process_info.hProcess,
            1000
        );
    if (wait_result == WAIT_TIMEOUT) {
        (void)TerminateProcess(
            process_info.hProcess,
            1
        );
        CloseHandle(process_info.hProcess);
        CloseHandle(process_info.hThread);
        return false;
    }

    DWORD exit_code = 1;
    const BOOL exit_success =
        GetExitCodeProcess(
            process_info.hProcess,
            &exit_code
        );
    CloseHandle(process_info.hProcess);
    CloseHandle(process_info.hThread);
    return exit_success &&
        exit_code == 0;
#else
    std::vector<std::string> formatted_args;
    formatted_args.reserve(3);
    formatted_args.push_back(command_string);
    if (!argument_string.empty()) {
        formatted_args.push_back(argument_string);
    }

    std::vector<char*> argv_ptrs;
    argv_ptrs.reserve(formatted_args.size() + 1);
    for (std::string& arg : formatted_args) {
        argv_ptrs.push_back(arg.data());
    }
    argv_ptrs.push_back(nullptr);

    const pid_t pid = ::fork();
    if (pid < 0) {
        return false;
    }
    if (pid == 0) {
        const int dev_null = ::open("/dev/null", O_RDWR);
        if (dev_null != -1) {
            ::dup2(dev_null, STDIN_FILENO);
            ::dup2(dev_null, STDOUT_FILENO);
            ::dup2(dev_null, STDERR_FILENO);
            ::close(dev_null);
        }
        ::execvp(argv_ptrs[0], argv_ptrs.data());
        ::_exit(127);
    }

    for (std::size_t wait_index = 0;
         wait_index < 100;
         ++wait_index) {
        int status = 0;
        const pid_t waited =
            ::waitpid(pid, &status, WNOHANG);
        if (waited == pid) {
            return WIFEXITED(status) &&
                WEXITSTATUS(status) == 0;
        }
        if (waited < 0) {
            return false;
        }
        struct timespec interval{};
        interval.tv_sec = 0;
        interval.tv_nsec =
            10 * 1000 * 1000;
        (void)::nanosleep(
            &interval,
            nullptr
        );
    }

    ::kill(pid, SIGKILL);
    int status = 0;
    (void)::waitpid(pid, &status, 0);
    return false;
#endif
}

bool ProcessKernel::execute_detached(
    const CommandConfig& config,
    const std::filesystem::path& target_path
) {
    const std::string path_str = target_path.string();

#if defined(_WIN32)
    std::string cmdline = config.command;
    bool replaced = false;

    for (const auto& arg : config.args) {
        cmdline += " ";
        if (arg == "{}") {
            cmdline += "\"" + path_str + "\"";
            replaced = true;
        } else {
            cmdline += arg;
        }
    }

    if (!replaced) {
        cmdline += " \"" + path_str + "\"";
    }

    STARTUPINFOA si{};
    PROCESS_INFORMATION pi{};
    si.cb = sizeof(si);

    const BOOL success = CreateProcessA(
        NULL,
        cmdline.data(),
        NULL,
        NULL,
        FALSE,
        DETACHED_PROCESS | CREATE_NO_WINDOW,
        NULL,
        NULL,
        &si,
        &pi
    );

    if (success) {
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
        return true;
    }
    return false;
#else
    std::vector<std::string> formatted_args;
    formatted_args.reserve(
        config.args.size() +
        process_extra_arg_capacity
    );
    formatted_args.push_back(config.command);

    bool replaced = false;
    for (const auto& arg : config.args) {
        if (arg == "{}") {
            formatted_args.push_back(path_str);
            replaced = true;
        } else {
            formatted_args.push_back(arg);
        }
    }

    if (!replaced) {
        formatted_args.push_back(path_str);
    }

    std::vector<char*> argv_ptrs;
    argv_ptrs.reserve(
        formatted_args.size() +
        argv_null_terminator_count
    );
    for (auto& arg : formatted_args) {
        argv_ptrs.push_back(arg.data());
    }
    argv_ptrs.push_back(nullptr);

    const pid_t pid = ::fork();

    if (pid < 0) {
        return false;
    }

    if (pid == 0) {
        const pid_t grand_child_pid = ::fork();

        if (grand_child_pid > 0) {
            ::_exit(0);
        }

        if (grand_child_pid == 0) {
            if (config.redirect_output_to_null) {
                const int dev_null = ::open("/dev/null", O_RDWR);
                if (dev_null != -1) {
                    ::dup2(dev_null, STDIN_FILENO);
                    ::dup2(dev_null, STDOUT_FILENO);
                    ::dup2(dev_null, STDERR_FILENO);
                    ::close(dev_null);
                }
            }

            ::execvp(argv_ptrs[0], argv_ptrs.data());
            ::_exit(127);
        }

        ::_exit(1);
    }

    ::waitpid(pid, nullptr, 0);
    return true;
#endif
}

bool ProcessKernel::execute_foreground(
    const CommandConfig& config,
    const std::filesystem::path& target_path
) {
    const std::string path_str = target_path.string();

#if defined(_WIN32)
    std::string cmdline = config.command;
    bool replaced = false;
    for (const auto& arg : config.args) {
        cmdline += " ";
        if (arg == "{}") {
            cmdline += "\"" + path_str + "\"";
            replaced = true;
        } else {
            cmdline += arg;
        }
    }
    if (!replaced) {
        cmdline += " \"" + path_str + "\"";
    }

    STARTUPINFOA si{};
    PROCESS_INFORMATION pi{};
    si.cb = sizeof(si);

    const BOOL success = CreateProcessA(NULL, cmdline.data(), NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi);
    if (success) {
        WaitForSingleObject(pi.hProcess, INFINITE);
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
        return true;
    }
    return false;
#else
    std::vector<std::string> formatted_args;
    formatted_args.reserve(
        config.args.size() +
        process_extra_arg_capacity
    );
    formatted_args.push_back(config.command);

    bool replaced = false;
    for (const auto& arg : config.args) {
        if (arg == "{}") {
            formatted_args.push_back(path_str);
            replaced = true;
        } else {
            formatted_args.push_back(arg);
        }
    }

    if (!replaced) {
        formatted_args.push_back(path_str);
    }

    std::vector<char*> argv_ptrs;
    argv_ptrs.reserve(
        formatted_args.size() +
        argv_null_terminator_count
    );
    for (auto& arg : formatted_args) {
        argv_ptrs.push_back(arg.data());
    }
    argv_ptrs.push_back(nullptr);

    const pid_t pid = ::fork();
    if (pid < 0) {
        return false;
    }

    if (pid == 0) {
        ::execvp(argv_ptrs[0], argv_ptrs.data());
        ::_exit(127);
    }

    int status = 0;
    ::waitpid(pid, &status, 0);
    return WIFEXITED(status) && (WEXITSTATUS(status) == 0);
#endif
}

} // namespace arex::kernels
