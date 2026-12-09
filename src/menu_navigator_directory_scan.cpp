#include <arex/menu_navigator.hpp>

#include <limits>
#include <span>
#include <arex/terminal_constants.hpp>

namespace arex {

bool MenuNavigator::poll_directory_size_updates() {
    _directory_size_menu_changed = false;
    _directory_size_scanner.poll();
    const bool changed = _directory_size_menu_changed;
    _directory_size_menu_changed = false;
    return changed;
}

void MenuNavigator::abort_directory_size_scan() noexcept {
    _directory_size_scanner.abort();
    _directory_size_scan_id = 0;
    _directory_size_root.clear();
    _directory_size_complete = false;
    _directory_loc_complete = false;
    _directory_metadata_cache.clear();
    _directory_menu_indices.clear();
    _directory_id_by_path.clear();
    _active_directory_ids.clear();
    _next_directory_id = 1;
    _directory_size_menu_changed = false;
    _directory_size_cache_initialized = false;
    _directory_scan_includes_loc = false;
}

void MenuNavigator::abort_directory_size_scan_keep_cache() noexcept {
    _directory_size_scanner.abort();
    _directory_size_scan_id = 0;
    _directory_size_menu_changed = false;
    _directory_scan_includes_loc = false;
}

void MenuNavigator::apply_directory_size_events(
    std::span<const DirectorySizeEvent> events
) {
    for (const DirectorySizeEvent& event : events) {
        if (event.scan_id != _directory_size_scan_id) {
            continue;
        }

        if (event.type ==
            DirectorySizeEventType::Complete) {
            _directory_size_complete = true;
            if (!_directory_size_root.empty()) {
                const std::uint32_t root_directory_id =
                    directory_id_for_path(_directory_size_root);
                ensure_directory_size_capacity(root_directory_id);
                DirectoryMetadataCache& metadata =
                    _directory_metadata_cache[root_directory_id];
                metadata.size = event.size;
                metadata.max_depth = event.max_depth;
                metadata.subdirectory_count =
                    event.subdirectory_count;
                metadata.file_count = event.file_count;
                metadata.ready = 1;
                if (event.loc_ready) {
                    metadata.loc_count = event.loc_count;
                    metadata.loc_ready = 1;
                    _directory_loc_complete = true;
                }
            }
            continue;
        }
        if (event.type !=
            DirectorySizeEventType::Update) {
            continue;
        }

        if (event.path.empty()) {
            continue;
        }

        const std::uint32_t directory_id =
            directory_id_for_path(event.path);
        ensure_directory_size_capacity(directory_id);
        DirectoryMetadataCache& metadata =
            _directory_metadata_cache[directory_id];
        metadata.size = event.size;
        metadata.max_depth = event.max_depth;
        metadata.subdirectory_count =
            event.subdirectory_count;
        metadata.file_count = event.file_count;
        metadata.ready = 1;
        if (event.loc_ready) {
            metadata.loc_count = event.loc_count;
            metadata.loc_ready = 1;
        }

        if (directory_id < _directory_menu_indices.size()) {
            const std::size_t menu_index =
                _directory_menu_indices[directory_id];
            if (menu_index < _render_state.menu_items.size() &&
                _render_state.menu_items[menu_index]
                    .directory_id == directory_id) {
                MenuItem& menu_item =
                    _render_state.menu_items[menu_index];
                if (_render_state.options.is_enabled(
                        OptionIndex::Size
                    )) {
                    menu_item.directory_size_status =
                        DirectorySizeStatus::Ready;
                    menu_item.directory_size = event.size;
                    _directory_size_menu_changed = true;
                }
                if (_render_state.options.is_enabled(
                        OptionIndex::DirDepth
                    )) {
                    menu_item.directory_depth_status =
                        DirectorySizeStatus::Ready;
                    menu_item.directory_max_depth =
                        event.max_depth;
                    _directory_size_menu_changed = true;
                }
                if (_render_state.options.is_enabled(
                        OptionIndex::DirCount
                    )) {
                    menu_item.directory_count_status =
                        DirectorySizeStatus::Ready;
                    menu_item.directory_subdirectory_count =
                        event.subdirectory_count;
                    menu_item.directory_file_count =
                        event.file_count;
                    _directory_size_menu_changed = true;
                }
                if (_render_state.options.is_enabled(
                        OptionIndex::LocCount
                    ) &&
                    event.loc_ready) {
                    menu_item.directory_loc_status =
                        DirectorySizeStatus::Ready;
                    menu_item.directory_loc_count =
                        event.loc_count;
                    _directory_size_menu_changed = true;
                }
            }
        }
    }
    recalculate_size_viewer_metrics();
}

void MenuNavigator::reconcile_directory_size_scan() {
    const bool structural_metadata_enabled =
        _render_state.options.is_enabled(
            OptionIndex::Size
        ) ||
        _render_state.options.is_enabled(
            OptionIndex::DirDepth
        ) ||
        _render_state.options.is_enabled(
            OptionIndex::DirCount
        );
    const bool loc_metadata_enabled =
        _render_state.options.is_enabled(
            OptionIndex::LocCount
        );
    if (!structural_metadata_enabled &&
        !loc_metadata_enabled) {
        if (_directory_size_scan_id != 0 ||
            !_directory_size_root.empty()) {
            abort_directory_size_scan_keep_cache();
        }
        return;
    }

    if (_directory_size_scanner.is_running()) {
        const bool needs_loc_upgrade =
            loc_metadata_enabled &&
            !_directory_scan_includes_loc;
        const bool can_drop_loc_work =
            !loc_metadata_enabled &&
            _directory_scan_includes_loc;
        if (!needs_loc_upgrade && !can_drop_loc_work) {
            return;
        }
        abort_directory_size_scan_keep_cache();
    }

    const bool structural_scan_needed =
        !_directory_size_complete;
    const bool loc_scan_needed =
        loc_metadata_enabled &&
        !_directory_loc_complete;
    if (!structural_scan_needed && !loc_scan_needed) {
        return;
    }

    _directory_size_cache_initialized = true;
    _directory_size_root = _initial_root;
    _directory_size_scan_id =
        _directory_size_scanner.start(
            _initial_root,
            [this](std::span<
                const DirectorySizeEvent
            > events) {
                apply_directory_size_events(events);
            },
            loc_metadata_enabled
        );
    _directory_scan_includes_loc =
        loc_metadata_enabled;
}

} // namespace arex
