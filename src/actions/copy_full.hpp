#ifndef AREX_ACTIONS_COPY_FULL_HPP
#define AREX_ACTIONS_COPY_FULL_HPP

#include "action.hpp"

namespace arex {

inline bool copy_full_action(
    ActionContext& context,
    const ActionItem&
) {
    const std::string full_path =
        context.target.lexically_normal().string();
    const bool success =
        context.fs_manager.copy_to_clipboard(full_path);
    context.render_state.status_message = success
        ? "[SUCCESS] Copied full path: " + full_path
        : "[FAILED] Could not copy path to clipboard";
    return success;
}

} // namespace arex

#endif // AREX_ACTIONS_COPY_FULL_HPP
