#ifndef AREX_ACTIONS_PROTECTED_PATHS_HPP
#define AREX_ACTIONS_PROTECTED_PATHS_HPP

#include <arex/fs_manager.hpp>
#include <filesystem>

namespace arex {

inline bool is_protected_top_level_directory(
    FsManager& fs_manager,
    const std::filesystem::path& target
) {
    return fs_manager.is_protected_path(target);
}

} // namespace arex

#endif // AREX_ACTIONS_PROTECTED_PATHS_HPP
