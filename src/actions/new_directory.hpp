#ifndef AREX_ACTIONS_NEW_DIRECTORY_HPP
#define AREX_ACTIONS_NEW_DIRECTORY_HPP

#include "action.hpp"
#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>

namespace arex {

inline bool new_directory_action(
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
        "New Dir Name:",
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
                    "Directory already exists"
                );
                return false;
            }
            if (ec) {
                terminal_input->show_error(
                    "Unable to check name"
                );
                return false;
            }

            bool created =
                fs_manager->create_directory(target, ec);
            if (ec || !created) {
                terminal_input->show_error(
                    ec
                        ? "Unable to create directory: " + ec.message()
                        : "Directory already exists"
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

inline ActionItem make_new_directory_action() {
    return ActionItem{
        .label = "New dir",
        .command = "",
        .args = {},
        .execution = ActionExecution::Builtin,
        .execute = new_directory_action
    };
}

} // namespace arex

#endif // AREX_ACTIONS_NEW_DIRECTORY_HPP
