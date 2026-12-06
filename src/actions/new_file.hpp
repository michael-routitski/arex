#ifndef AREX_ACTIONS_NEW_FILE_HPP
#define AREX_ACTIONS_NEW_FILE_HPP

#include "action.hpp"
#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>

namespace arex {

inline bool new_file_action(
    ActionContext& context,
    const ActionItem&
) {
    TerminalInputRenderer* terminal_input =
        &context.terminal_input_renderer;
    std::filesystem::path* current_dir =
        &context.current_dir;
    DirectoryScanner* scanner =
        &context.scanner;
    std::vector<DirectoryItem>* scanned_items =
        &context.scanned_items;
    RenderState* render_state =
        &context.render_state;
    FsManager* fs_manager =
        &context.fs_manager;

    context.terminal_input_renderer.get_input(
        "New file name:",
        [terminal_input,
         current_dir,
         scanner,
         scanned_items,
         render_state,
         fs_manager](std::string_view name) {
            if (!fs_manager->is_valid_name(name)) {
                terminal_input->show_error(
                    "Invalid name"
                );
                return false;
            }

            const std::filesystem::path target =
                *current_dir / std::string(name);
            std::error_code ec;
            if (fs_manager->exists(target, ec)) {
                terminal_input->show_error(
                    "File already exists"
                );
                return false;
            }
            if (ec) {
                terminal_input->show_error(
                    "Unable to check name"
                );
                return false;
            }

            if (!fs_manager->create_file(target, ec)) {
                terminal_input->show_error(
                    ec
                        ? "Unable to create file: " + ec.message()
                        : "Unable to create file"
                );
                return false;
            }

            if (!scanner->scan(
                    *current_dir,
                    *scanned_items
                )) {
                render_state->status_message =
                    "[SUCCESS] Created " + target.filename().string() +
                    " (Failed to rescan directory)";
            } else {
                render_state->status_message =
                    "[SUCCESS] Created " +
                    target.filename().string();
            }
            return true;
        }
    );
    return true;
}

inline ActionItem make_new_file_action() {
    return ActionItem{
        .label = "New file",
        .command = "",
        .args = {},
        .execution = ActionExecution::Builtin,
        .execute = new_file_action
    };
}

} // namespace arex

#endif // AREX_ACTIONS_NEW_FILE_HPP
