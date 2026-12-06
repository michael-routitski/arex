#ifndef AREX_ACTIONS_DELETE_DIRECTORY_HPP
#define AREX_ACTIONS_DELETE_DIRECTORY_HPP

#include "action.hpp"
#include "protected_paths.hpp"

#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>

namespace arex {

inline bool delete_directory_action(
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
            if (is_protected_top_level_directory(
                    *fs_manager,
                    target
                )) {
                terminal_input->show_error(
                    "Cannot delete a protected top-level directory"
                );
                return false;
            }
            if (!fs_manager->exists(target, ec)) {
                terminal_input->show_error(
                    "Directory no longer exists"
                );
                return false;
            }
            if (ec) {
                terminal_input->show_error(
                    "Unable to check directory"
                );
                return false;
            }
            if (!fs_manager->is_directory(target, ec) ||
                ec) {
                terminal_input->show_error(
                    "Directory no longer exists"
                );
                return false;
            }

            const std::uintmax_t removed =
                fs_manager->remove_all(target, ec);
            if (ec ||
                removed == 0) {
                terminal_input->show_error(
                    ec
                        ? "Unable to delete directory: " + ec.message()
                        : "Unable to delete directory"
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

inline ActionItem make_delete_directory_action() {
    return ActionItem{
        .label = "Delete dir",
        .command = "",
        .args = {},
        .execution = ActionExecution::Builtin,
        .execute = delete_directory_action
    };
}

} // namespace arex

#endif // AREX_ACTIONS_DELETE_DIRECTORY_HPP
