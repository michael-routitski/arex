#ifndef AREX_ACTIONS_DELETE_FILE_HPP
#define AREX_ACTIONS_DELETE_FILE_HPP

#include "action.hpp"

#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>

namespace arex {

inline bool delete_file_action(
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
    const std::filesystem::path target = context.target;
    const std::string target_name =
        target.filename().string();
    FsManager* fs_manager =
        &context.fs_manager;

    terminal_input->get_input(
        "Delete " + target_name + " [y/N]? ",
        [terminal_input,
         current_dir,
         scanner,
         scanned_items,
         render_state,
         target,
         target_name,
         fs_manager](std::string_view response) {
            if (response.empty() ||
                response == "n" ||
                response == "N") {
                render_state->status_message =
                    "[CANCELLED] Delete cancelled.";
                return true;
            }
            if (response != "y" &&
                response != "Y") {
                terminal_input->show_error("Enter y or n");
                return false;
            }

            std::error_code ec;
            if (!fs_manager->exists(target, ec)) {
                terminal_input->show_error(
                    "File no longer exists"
                );
                return false;
            }
            if (ec) {
                terminal_input->show_error(
                    "Unable to check file"
                );
                return false;
            }
            if (!fs_manager->remove_file(target, ec) ||
                ec) {
                terminal_input->show_error(
                    ec
                        ? "Unable to delete file: " + ec.message()
                        : "Unable to delete file"
                );
                return false;
            }

            if (!scanner->scan(
                    *current_dir,
                    *scanned_items
                )) {
                render_state->status_message =
                    "[SUCCESS] Deleted " + target_name +
                    " (Failed to rescan directory)";
            } else {
                render_state->status_message =
                    "[SUCCESS] Deleted " + target_name;
            }
            return true;
        },
        kernels::TerminalForeground::Yellow
    );
    return true;
}

inline ActionItem make_delete_file_action() {
    return ActionItem{
        .label = "Delete file",
        .command = "",
        .args = {},
        .execution = ActionExecution::Builtin,
        .execute = delete_file_action
    };
}

} // namespace arex

#endif // AREX_ACTIONS_DELETE_FILE_HPP
