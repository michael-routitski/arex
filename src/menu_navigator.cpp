#include <arex/menu_navigator.hpp>

#include <algorithm>
#include <filesystem>
#include <limits>
#include <arex/terminal_constants.hpp>

namespace arex {

MenuNavigator::MenuNavigator()
    : _scanner(_fs_manager),
      _directory_size_scanner(
          _fs_manager,
          directory_size_scanner_default_worker_count
      ),
      _previewer(
          _fs_manager,
          terminal_constants::PREVIEW_MAX_LINES + 1,
          file_previewer_default_max_bytes
      ) {
    _directory_metadata_cache.assign(
        directory_size_scanner_node_initial_capacity,
        {}
    );
    _directory_menu_indices.assign(
        directory_size_scanner_node_initial_capacity,
        std::numeric_limits<std::size_t>::max()
    );
}

bool MenuNavigator::initialize(int argc, char** argv) {
    std::error_code current_ec;
    _current_dir =
        _fs_manager.current_path(current_ec);
    if (current_ec) {
        return false;
    }
    if (argc > 1) {
        std::filesystem::path requested_path(argv[1]);
        std::error_code ec;
        if (_fs_manager.exists(requested_path, ec) &&
            _fs_manager.is_directory(requested_path, ec)) {
            _current_dir =
                _fs_manager.canonical(requested_path, ec);
        }
    }
    _initial_root = _current_dir;

    if (!_scanner.scan(_current_dir, _scanned_items)) {
        return false;
    }
    refresh();
    return true;
}

void MenuNavigator::render() {
    _canvas.render(_render_state);
}

void MenuNavigator::leave_alternate_screen() {
    abort_directory_size_scan();
    _canvas.leave_alternate_screen();
}

bool MenuNavigator::running() const noexcept {
    return _running;
}

TerminalCanvas& MenuNavigator::canvas() noexcept {
    return _canvas;
}

kernels::KeyboardKernel& MenuNavigator::keyboard_kernel() noexcept {
    return _keyboard_kernel;
}

DirectoryScanner& MenuNavigator::scanner() noexcept {
    return _scanner;
}

FsManager& MenuNavigator::fs_manager() noexcept {
    return _fs_manager;
}

std::filesystem::path& MenuNavigator::current_dir() noexcept {
    return _current_dir;
}

const std::filesystem::path& MenuNavigator::current_dir() const noexcept {
    return _current_dir;
}

std::vector<DirectoryItem>& MenuNavigator::scanned_items() noexcept {
    return _scanned_items;
}

RenderState& MenuNavigator::render_state() noexcept {
    return _render_state;
}

std::size_t& MenuNavigator::selected_index() noexcept {
    return _selected_index;
}

OptionsState& MenuNavigator::options_state() noexcept {
    return _render_state.options;
}

void MenuNavigator::ensure_directory_size_capacity(
    std::uint32_t directory_id
) {
    if (directory_id == 0) {
        return;
    }
    const std::size_t required =
        static_cast<std::size_t>(directory_id) + 1;
    if (_directory_metadata_cache.size() < required) {
        _directory_metadata_cache.resize(required, {});
    }
    if (_directory_menu_indices.size() < required) {
        _directory_menu_indices.resize(
            required,
            std::numeric_limits<std::size_t>::max()
        );
    }
}

std::uint32_t MenuNavigator::directory_id_for_path(
    const std::filesystem::path& path
) {
    const auto existing =
        _directory_id_by_path.find(path);
    if (existing != _directory_id_by_path.end()) {
        return existing->second;
    }

    const std::uint32_t directory_id =
        _next_directory_id++;
    _directory_id_by_path.emplace(path, directory_id);
    ensure_directory_size_capacity(directory_id);
    return directory_id;
}

void MenuNavigator::assign_directory_ids() {
    for (DirectoryItem& item : _scanned_items) {
        if (item.type != FileType::Directory) {
            item.directory_id = 0;
            continue;
        }
        item.directory_id =
            directory_id_for_path(_current_dir / item.name);
    }
}

void MenuNavigator::recalculate_column_layout() noexcept {
    _render_state.name_column_start =
        _render_state.options.name_column_start();
    std::size_t fixed_width = 0;
    if (_render_state.options.is_enabled(
            OptionIndex::Attributes
        )) {
        fixed_width +=
            terminal_constants::ATTRIBUTE_COLUMN_SPACING;
    }
    if (_render_state.options.is_enabled(
            OptionIndex::Created
        )) {
        fixed_width +=
            terminal_constants::TIMESTAMP_COLUMN_SPACING;
    }
    if (_render_state.options.is_enabled(
            OptionIndex::Modified
        )) {
        fixed_width +=
            terminal_constants::TIMESTAMP_COLUMN_SPACING;
    }
    const std::size_t name_width =
        _render_state.longest_name >
            terminal_constants::MINIMUM_NAME_WIDTH
            ? _render_state.longest_name
            : terminal_constants::MINIMUM_NAME_WIDTH;
    _render_state.size_column_start =
        _render_state.name_column_start +
        name_width +
        terminal_constants::NAME_METADATA_GAP +
        fixed_width;
    constexpr std::size_t column_width =
        terminal_constants::TABLE_COLUMN_WIDTH;
    _render_state.loc_column_start =
        _render_state.size_column_start +
        terminal_constants::VALUE_COLUMN_WIDTH;
    _render_state.depth_column_start =
        _render_state.loc_column_start +
        terminal_constants::VALUE_COLUMN_WIDTH;
    _render_state.dirs_column_start =
        _render_state.depth_column_start +
        column_width;
    _render_state.files_column_start =
        _render_state.dirs_column_start +
        column_width;
}

namespace {

[[nodiscard]] std::uint8_t size_viewer_percentage(
    std::uint64_t value,
    std::uint64_t total
) noexcept {
    if (total == 0 || value == 0) {
        return 0;
    }
    if (value >= total) {
        return 100;
    }
    const double ratio =
        static_cast<double>(value) /
        static_cast<double>(total);
    const std::uint8_t percentage =
        static_cast<std::uint8_t>(
            ratio * 100.0 + 0.5
        );
    return percentage > 100
        ? 100
        : percentage;
}

void add_top_two(
    std::uint64_t value,
    std::uint64_t& highest,
    std::uint64_t& second
) noexcept {
    if (value > highest) {
        second = highest;
        highest = value;
    } else if (value > second &&
               value < highest) {
        second = value;
    }
}

[[nodiscard]] SizeViewerRank size_viewer_rank(
    std::uint64_t value,
    std::uint64_t highest,
    std::uint64_t second
) noexcept {
    if (value == 0) {
        return SizeViewerRank::Normal;
    }
    if (value == highest) {
        return SizeViewerRank::Highest;
    }
    if (second < highest &&
        value == second) {
        return SizeViewerRank::Second;
    }
    return SizeViewerRank::Normal;
}

} // namespace

void MenuNavigator::recalculate_size_viewer_metrics() noexcept {
    std::uint64_t file_size_total = 0;
    std::uint64_t directory_size_total = 0;
    std::uint64_t file_loc_total = 0;
    std::uint64_t directory_loc_total = 0;
    std::uint64_t file_size_highest = 0;
    std::uint64_t file_size_second = 0;
    std::uint64_t directory_size_highest = 0;
    std::uint64_t directory_size_second = 0;
    std::uint64_t file_loc_highest = 0;
    std::uint64_t file_loc_second = 0;
    std::uint64_t directory_loc_highest = 0;
    std::uint64_t directory_loc_second = 0;

    for (MenuItem& item : _render_state.menu_items) {
        item.file_size_percentage = 0;
        item.file_loc_percentage = 0;
        item.directory_size_percentage = 0;
        item.directory_loc_percentage = 0;
        item.file_size_rank = SizeViewerRank::Normal;
        item.file_loc_rank = SizeViewerRank::Normal;
        item.directory_size_rank = SizeViewerRank::Normal;
        item.directory_loc_rank = SizeViewerRank::Normal;

        if (item.kind == ItemKind::File) {
            if (item.file_size_visible) {
                file_size_total += item.file_size;
                add_top_two(
                    item.file_size,
                    file_size_highest,
                    file_size_second
                );
            }
            if (item.file_loc_count_visible) {
                file_loc_total += item.file_loc_count;
                add_top_two(
                    item.file_loc_count,
                    file_loc_highest,
                    file_loc_second
                );
            }
        } else if (item.kind == ItemKind::Directory) {
            if (item.directory_size_status ==
                DirectorySizeStatus::Ready) {
                directory_size_total += item.directory_size;
                add_top_two(
                    item.directory_size,
                    directory_size_highest,
                    directory_size_second
                );
            }
            if (item.directory_loc_status ==
                DirectorySizeStatus::Ready) {
                directory_loc_total +=
                    item.directory_loc_count;
                add_top_two(
                    item.directory_loc_count,
                    directory_loc_highest,
                    directory_loc_second
                );
            }
        }
    }

    const std::uint64_t size_total =
        file_size_total + directory_size_total;
    const std::uint64_t loc_total =
        file_loc_total + directory_loc_total;

    for (MenuItem& item : _render_state.menu_items) {
        if (item.kind == ItemKind::File) {
            item.file_size_percentage =
                size_viewer_percentage(
                    item.file_size,
                    size_total
                );
            item.file_loc_percentage =
                size_viewer_percentage(
                    item.file_loc_count,
                    loc_total
                );
            item.file_size_rank =
                size_viewer_rank(
                    item.file_size,
                    file_size_highest,
                    file_size_second
                );
            item.file_loc_rank =
                size_viewer_rank(
                    item.file_loc_count,
                    file_loc_highest,
                    file_loc_second
                );
        } else if (item.kind == ItemKind::Directory) {
            item.directory_size_percentage =
                size_viewer_percentage(
                    item.directory_size,
                    size_total
                );
            item.directory_loc_percentage =
                size_viewer_percentage(
                    item.directory_loc_count,
                    loc_total
                );
            item.directory_size_rank =
                size_viewer_rank(
                    item.directory_size,
                    directory_size_highest,
                    directory_size_second
                );
            item.directory_loc_rank =
                size_viewer_rank(
                    item.directory_loc_count,
                    directory_loc_highest,
                    directory_loc_second
                );
        }
    }
}

void MenuNavigator::update_render_menu() {
    _render_state.menu_items.clear();
    _render_state.menu_items.reserve(
        _scanned_items.size() +
        terminal_constants::ROOT_ACTION_ROW_COUNT
    );
    assign_directory_ids();

    std::size_t longest_name = 0;
    for (const DirectoryItem& item : _scanned_items) {
        if (item.type == FileType::Regular ||
            item.type == FileType::Directory) {
            longest_name = std::max(
                longest_name,
                item.longest_name
            );
        }
    }
    _render_state.longest_name = longest_name;
    recalculate_column_layout();

    for (const std::uint32_t directory_id :
         _active_directory_ids) {
        if (directory_id < _directory_menu_indices.size()) {
            _directory_menu_indices[directory_id] =
                std::numeric_limits<std::size_t>::max();
        }
    }
    _active_directory_ids.clear();
    _active_directory_ids.reserve(_scanned_items.size());

    for (std::size_t item_index = 0;
         item_index < _scanned_items.size();
         ++item_index) {
        const DirectoryItem& item =
            _scanned_items[item_index];
        DirectorySizeStatus directory_size_status =
            DirectorySizeStatus::None;
        std::uint64_t directory_size = 0;
        DirectorySizeStatus directory_depth_status =
            DirectorySizeStatus::None;
        std::uint32_t directory_max_depth = 0;
        DirectorySizeStatus directory_count_status =
            DirectorySizeStatus::None;
        std::uint32_t directory_subdirectory_count = 0;
        std::uint32_t directory_file_count = 0;
        DirectorySizeStatus directory_loc_status =
            DirectorySizeStatus::None;
        std::uint64_t directory_loc_count = 0;
        std::array<
            char,
            terminal_constants::ATTRIBUTE_TEXT_CAPACITY
        > attributes{};
        std::array<
            char,
            terminal_constants::TIMESTAMP_TEXT_CAPACITY
        > created_text{};
        std::array<
            char,
            terminal_constants::TIMESTAMP_TEXT_CAPACITY
        > modified_text{};
        const bool attributes_visible =
            _render_state.options.is_enabled(
                OptionIndex::Attributes
            );
        const bool created_visible =
            _render_state.options.is_enabled(
                OptionIndex::Created
            );
        const bool modified_visible =
            _render_state.options.is_enabled(
                OptionIndex::Modified
            );
        if (_render_state.options.is_enabled(
                OptionIndex::Attributes
            )) {
            attributes = item.attributes;
        }
        if (_render_state.options.is_enabled(
                OptionIndex::Created
            )) {
            created_text = item.created_text;
        }
        if (_render_state.options.is_enabled(
                OptionIndex::Modified
            )) {
            modified_text = item.modified_text;
        }
        if (item.type == FileType::Directory &&
            (
                _render_state.options.is_enabled(
                    OptionIndex::Size
                ) ||
                _render_state.options.is_enabled(
                    OptionIndex::DirDepth
                ) ||
                _render_state.options.is_enabled(
                    OptionIndex::DirCount
                ) ||
                _render_state.options.is_enabled(
                    OptionIndex::LocCount
                )
            )) {
            const std::uint32_t directory_id =
                item.directory_id;
            const DirectoryMetadataCache* metadata =
                directory_id <
                        _directory_metadata_cache.size()
                    ? &_directory_metadata_cache[directory_id]
                    : nullptr;
            if (            _render_state.options.is_enabled(
                OptionIndex::Size
            )) {
                if (metadata != nullptr &&
                    metadata->ready != 0) {
                    directory_size_status =
                        DirectorySizeStatus::Ready;
                    directory_size = metadata->size;
                } else {
                    directory_size_status =
                        DirectorySizeStatus::Waiting;
                }
            }
            if (_render_state.options.is_enabled(
                    OptionIndex::DirDepth
                )) {
                if (metadata != nullptr &&
                    metadata->ready != 0) {
                    directory_depth_status =
                        DirectorySizeStatus::Ready;
                    directory_max_depth =
                        metadata->max_depth;
                } else {
                    directory_depth_status =
                        DirectorySizeStatus::Waiting;
                }
            }
            if (_render_state.options.is_enabled(
                    OptionIndex::DirCount
                )) {
                if (metadata != nullptr &&
                    metadata->ready != 0) {
                    directory_count_status =
                        DirectorySizeStatus::Ready;
                    directory_subdirectory_count =
                        metadata->subdirectory_count;
                    directory_file_count =
                        metadata->file_count;
                } else {
                    directory_count_status =
                        DirectorySizeStatus::Waiting;
                }
            }
            if (_render_state.options.is_enabled(
                    OptionIndex::LocCount
                )) {
                if (metadata != nullptr &&
                    metadata->ready != 0) {
                    directory_loc_status =
                        DirectorySizeStatus::Ready;
                    directory_loc_count =
                        metadata->loc_count;
                } else {
                    directory_loc_status =
                        DirectorySizeStatus::Waiting;
                }
            }
            ensure_directory_size_capacity(directory_id);
            _directory_menu_indices[directory_id] =
                item_index;
            _active_directory_ids.push_back(directory_id);
        }
        _render_state.menu_items.push_back(MenuItem{
            .name = item.name,
            .kind = item.type == FileType::Directory
                ? ItemKind::Directory
                : ItemKind::File,
            .file_size = item.file_size,
            .file_size_visible =
                item.type == FileType::Regular &&
                _render_state.options.is_enabled(
                    OptionIndex::Size
                ),
            .file_loc_count = item.loc_count,
            .file_loc_count_visible =
                item.type == FileType::Regular &&
                _render_state.options.is_enabled(
                    OptionIndex::LocCount
                ),
            .directory_size_status = directory_size_status,
            .directory_size = directory_size,
            .directory_depth_status =
                directory_depth_status,
            .directory_max_depth =
                directory_max_depth,
            .directory_count_status =
                directory_count_status,
            .directory_subdirectory_count =
                directory_subdirectory_count,
            .directory_file_count =
                directory_file_count,
            .directory_loc_status =
                directory_loc_status,
            .directory_loc_count =
                directory_loc_count,
            .attributes = attributes,
            .created_text = created_text,
            .modified_text = modified_text,
            .attributes_visible = attributes_visible,
            .created_visible = created_visible,
            .modified_visible = modified_visible,
            .name_width = item.name_width,
            .directory_id =
                item.type == FileType::Directory
                    ? item.directory_id
                    : 0
        });
    }

    _render_state.menu_items.push_back(MenuItem{
        .name = "Dir Actions ...",
        .kind = ItemKind::Action,
        .file_size = 0,
        .action_label = terminal_constants::ROOT_ACTION_LABEL,
        .action_name_foreground =
            kernels::TerminalForeground::Yellow
    });
    _render_state.menu_items.push_back(MenuItem{
        .name = "Options ...",
        .kind = ItemKind::Action,
        .file_size = 0,
        .action_label = terminal_constants::OPTIONS_ACTION_LABEL,
        .action_label_foreground =
            kernels::TerminalForeground::Magenta,
        .action_name_foreground =
            kernels::TerminalForeground::Magenta
    });
    recalculate_size_viewer_metrics();
}

void MenuNavigator::update_preview() {
    _render_state.preview_lines.clear();
    _render_state.preview_overflow = false;
    constexpr std::size_t max_lines =
        terminal_constants::PREVIEW_MAX_LINES;

    if (_scanned_items.empty() || _selected_index >= _scanned_items.size()) {
        if (_selected_index == _scanned_items.size()) {
            _render_state.preview_lines.emplace_back(
                "[ Folder Actions: Perform operations on current directory ]"
            );
        } else {
            _render_state.preview_lines.emplace_back("[ Empty Directory ]");
        }
        return;
    }

    const DirectoryItem& selected_item = _scanned_items[_selected_index];
    const std::filesystem::path target_path =
        _current_dir / selected_item.name;

    if (selected_item.type == FileType::Directory) {
        std::vector<DirectoryItem> dir_contents;
        if (_scanner.scan(target_path, dir_contents) && !dir_contents.empty()) {
            const std::size_t limit =
                max_lines > 1 ? max_lines - 1 : 1;
            const std::size_t count =
                std::min(limit, dir_contents.size());

            for (std::size_t i = 0; i < count; ++i) {
                const std::string prefix =
                    dir_contents[i].type == FileType::Directory
                        ? "[DIR]  "
                        : "       ";
                _render_state.preview_lines.push_back(
                    prefix + dir_contents[i].name
                );
            }

            if (dir_contents.size() > limit) {
                _render_state.preview_lines.emplace_back("...");
                _render_state.preview_overflow = true;
            }
        } else {
            _render_state.preview_lines.emplace_back("[ Empty Directory ]");
        }
        return;
    }

    PreviewResult result;
    if (_previewer.preview_file(target_path, _preview_buffer, result)) {
        if (result.is_binary) {
            _render_state.preview_lines.emplace_back("[ Binary File ]");
        } else if (result.is_empty) {
            _render_state.preview_lines.emplace_back("[ Empty File ]");
        } else {
            _render_state.preview_lines.reserve(result.lines.size());
            for (const auto line_view : result.lines) {
                _render_state.preview_lines.emplace_back(line_view);
            }
            _render_state.preview_overflow = result.has_overflow;
        }
    } else {
        _render_state.preview_lines.emplace_back(
            "[ Error reading preview ]"
        );
    }
}

void MenuNavigator::open_preview_zoom() {
    if (_selected_index >= _scanned_items.size()) {
        return;
    }

    const DirectoryItem& selected =
        _scanned_items[_selected_index];
    if (selected.type == FileType::Directory ||
        selected.type == FileType::Unknown ||
        selected.type == FileType::Other) {
        return;
    }

    const std::filesystem::path target =
        _current_dir / selected.name;
    std::error_code file_ec;
    if (!_fs_manager.is_regular_file(target, file_ec) ||
        file_ec) {
        return;
    }
    _render_state.preview_zoom_path =
        target.lexically_normal().string();
    _render_state.preview_lines.clear();
    _render_state.preview_overflow = false;
    _render_state.preview_scroll = 0;

    PreviewResult result;
    if (_previewer.read_entire_file(
            target,
            _preview_buffer,
            result
        )) {
        if (result.is_binary) {
            _render_state.preview_lines.emplace_back(
                "[ Binary File ]"
            );
        } else if (result.is_empty) {
            _render_state.preview_lines.emplace_back(
                "[ Empty File ]"
            );
        } else {
            _render_state.preview_lines.reserve(result.lines.size());
            for (const std::string_view line_view : result.lines) {
                _render_state.preview_lines.emplace_back(line_view);
            }
        }
    } else {
        _render_state.preview_lines.emplace_back(
            "[ Error reading preview ]"
        );
    }
    _render_state.preview_zoom = true;
}

void MenuNavigator::close_preview_zoom() {
    _render_state.preview_zoom = false;
    _render_state.preview_scroll = 0;
    _render_state.preview_zoom_path.clear();
    update_preview();
}

std::size_t MenuNavigator::zoom_preview_visible_rows() const noexcept {
    const TerminalSize terminal =
        TerminalCanvas::get_terminal_size();
    const std::size_t current_lines =
        std::min(
            terminal.rows,
            TerminalLineBuffer::capacity_value
        );
    return current_lines > 1
        ? current_lines - 1
        : std::size_t{0};
}

void MenuNavigator::refresh() {
    _render_state.current_path = _current_dir.string();
    _render_state.menu_viewport_start_override = false;
    reconcile_directory_size_scan();
    update_render_menu();
    update_preview();
}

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
    _directory_metadata_cache.clear();
    _directory_menu_indices.clear();
    _directory_id_by_path.clear();
    _active_directory_ids.clear();
    _next_directory_id = 1;
    _directory_size_menu_changed = false;
    _directory_size_cache_initialized = false;
}

void MenuNavigator::abort_directory_size_scan_keep_cache() noexcept {
    _directory_size_scanner.abort();
    _directory_size_scan_id = 0;
    _directory_size_complete = false;
    _directory_size_menu_changed = false;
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
                metadata.loc_count = event.loc_count;
                metadata.ready = 1;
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
        metadata.loc_count = event.loc_count;
        metadata.ready = 1;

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
                    )) {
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
    const bool metadata_enabled =
        _render_state.options.is_enabled(
            OptionIndex::Size
        ) ||
        _render_state.options.is_enabled(
            OptionIndex::DirDepth
        ) ||
        _render_state.options.is_enabled(
            OptionIndex::DirCount
        ) ||
        _render_state.options.is_enabled(
            OptionIndex::LocCount
        );
    if (!metadata_enabled) {
        if (_directory_size_scan_id != 0 ||
            !_directory_size_root.empty()) {
            abort_directory_size_scan_keep_cache();
        }
        return;
    }

    if (_directory_size_cache_initialized) {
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
            }
        );
}

MenuEvent MenuNavigator::handle_key(kernels::KeyCode key) {
    const std::size_t total_menu_count =
        _scanned_items.size() +
        terminal_constants::ROOT_ACTION_ROW_COUNT;
    _render_state.menu_viewport_start_override = false;

    if (_render_state.preview_zoom) {
        const std::size_t visible_rows =
            zoom_preview_visible_rows();
        const std::size_t max_scroll =
            visible_rows < _render_state.preview_lines.size()
                ? _render_state.preview_lines.size() - visible_rows
                : std::size_t{0};

        switch (key) {
            case kernels::KeyCode::Up:
                if (_render_state.preview_scroll > 0) {
                    --_render_state.preview_scroll;
                }
                break;
            case kernels::KeyCode::Down:
                if (_render_state.preview_scroll < max_scroll) {
                    ++_render_state.preview_scroll;
                }
                break;
            case kernels::KeyCode::PageUp:
                _render_state.preview_scroll =
                    visible_rows <
                            _render_state.preview_scroll
                        ? _render_state.preview_scroll -
                            visible_rows
                        : std::size_t{0};
                break;
            case kernels::KeyCode::PageDown:
                _render_state.preview_scroll =
                    visible_rows > 0
                        ? std::min(
                            max_scroll,
                            _render_state.preview_scroll +
                                visible_rows
                        )
                        : std::size_t{0};
                break;
            case kernels::KeyCode::Home:
                _render_state.preview_scroll = 0;
                break;
            case kernels::KeyCode::End:
                _render_state.preview_scroll = max_scroll;
                break;
            case kernels::KeyCode::Left:
            case kernels::KeyCode::Backspace:
            case kernels::KeyCode::Backslash:
                close_preview_zoom();
                break;
            case kernels::KeyCode::Escape:
                abort_directory_size_scan();
                _running = false;
                break;
            case kernels::KeyCode::Right:
            case kernels::KeyCode::Enter:
                break;
            default:
                break;
        }
        return MenuEvent{};
    }

    switch (key) {
        case kernels::KeyCode::Up:
            if (_selected_index > 0) {
                --_selected_index;
                _render_state.selected_index = _selected_index;
                _render_state.status_message.clear();
                update_preview();
            }
            break;
        case kernels::KeyCode::Down:
            if (_selected_index + 1 < total_menu_count) {
                ++_selected_index;
                _render_state.selected_index = _selected_index;
                _render_state.status_message.clear();
                update_preview();
            }
            break;
        case kernels::KeyCode::Home:
            _selected_index = 0;
            _render_state.selected_index = 0;
            _render_state.status_message.clear();
            update_preview();
            break;
        case kernels::KeyCode::End:
            _selected_index = total_menu_count - 1;
            _render_state.selected_index = _selected_index;
            _render_state.status_message.clear();
            update_preview();
            break;
        case kernels::KeyCode::PageUp:
            if (_render_state.menu_viewport_start > 0) {
                const std::size_t visible_count =
                    _render_state.menu_viewport_end >
                        _render_state.menu_viewport_start
                        ? _render_state.menu_viewport_end -
                            _render_state.menu_viewport_start
                        : 0;
                _selected_index =
                    visible_count > 0 &&
                    _render_state.menu_viewport_start > visible_count
                        ? _render_state.menu_viewport_start -
                            visible_count
                        : 0;
                _render_state.menu_viewport_start = _selected_index;
                _render_state.menu_viewport_start_override = true;
            } else {
                _selected_index = 0;
            }
            _render_state.selected_index = _selected_index;
            _render_state.status_message.clear();
            update_preview();
            break;
        case kernels::KeyCode::PageDown:
            if (_render_state.menu_viewport_end > 0 &&
                _render_state.menu_viewport_end < total_menu_count) {
                _selected_index = _render_state.menu_viewport_end - 1;
                _render_state.menu_viewport_start = _selected_index;
                _render_state.menu_viewport_start_override = true;
            } else {
                _selected_index = total_menu_count - 1;
            }
            _render_state.selected_index = _selected_index;
            _render_state.status_message.clear();
            update_preview();
            break;
        case kernels::KeyCode::Insert:
            return {
                MenuEventType::OpenNewFileInput,
                _current_dir
            };
        case kernels::KeyCode::ShiftInsert:
            return {
                MenuEventType::OpenNewDirectoryInput,
                _current_dir
            };
        case kernels::KeyCode::Delete:
            if (_selected_index < _scanned_items.size()) {
                const DirectoryItem& selected =
                    _scanned_items[_selected_index];
                const std::filesystem::path target =
                    _current_dir / selected.name;
                if (selected.type == FileType::Directory) {
                    return {
                        MenuEventType::OpenDeleteDirectoryInput,
                        target
                    };
                }
                if (selected.type == FileType::Regular) {
                    return {
                        MenuEventType::OpenDeleteFileInput,
                        target
                    };
                }
            }
            break;
        case kernels::KeyCode::Right:
        case kernels::KeyCode::Enter:
            if (_selected_index == _scanned_items.size() + 1) {
                return {MenuEventType::OpenOptions, {}};
            }
            if (_selected_index == _scanned_items.size()) {
                return {
                    MenuEventType::OpenDirectoryActions,
                    _current_dir
                };
            }
            if (_selected_index < _scanned_items.size()) {
                const DirectoryItem& selected =
                    _scanned_items[_selected_index];
                const std::filesystem::path target =
                    _current_dir / selected.name;
                if (selected.type == FileType::Directory) {
                    std::error_code ec;
                    if (_scanner.scan(target, _scanned_items)) {
                        _return_selection_names.push_back(
                            selected.name
                        );
                        _current_dir =
                            _fs_manager.canonical(target, ec);
                        _selected_index = 0;
                        _render_state.selected_index = 0;
                        _render_state.status_message.clear();
                        refresh();
                    } else {
                        reconcile_directory_size_scan();
                        update_render_menu();
                    }
                } else {
                    return {
                        MenuEventType::OpenFileActions,
                        target
                    };
                }
            }
            break;
        case kernels::KeyCode::Left:
        case kernels::KeyCode::Backspace:
            if (_current_dir == _initial_root) {
                abort_directory_size_scan();
                _running = false;
            } else if (_current_dir.has_parent_path()) {
                const std::filesystem::path parent =
                    _current_dir.parent_path();
                if (_scanner.scan(parent, _scanned_items)) {
                    std::string return_selection_name;
                    if (!_return_selection_names.empty()) {
                        return_selection_name =
                            std::move(
                                _return_selection_names.back()
                            );
                        _return_selection_names.pop_back();
                    }
                    _current_dir = parent;
                    _selected_index = 0;
                    if (!return_selection_name.empty()) {
                        for (std::size_t item_index = 0;
                             item_index <
                                 _scanned_items.size();
                             ++item_index) {
                            if (_scanned_items[item_index].name ==
                                return_selection_name) {
                                _selected_index = item_index;
                                break;
                            }
                        }
                    }
                    _render_state.selected_index =
                        _selected_index;
                    _render_state.status_message.clear();
                    refresh();
                } else {
                    reconcile_directory_size_scan();
                    update_render_menu();
                }
            }
            break;
        case kernels::KeyCode::Escape:
            abort_directory_size_scan();
            _running = false;
            break;
        case kernels::KeyCode::One:
            _render_state.options.toggle(OptionIndex::Size);
            _render_state.status_message.clear();
            reconcile_directory_size_scan();
            update_render_menu();
            break;
        case kernels::KeyCode::Two:
            _render_state.options.toggle(OptionIndex::DirDepth);
            _render_state.status_message.clear();
            reconcile_directory_size_scan();
            update_render_menu();
            break;
        case kernels::KeyCode::Three:
            _render_state.options.toggle(OptionIndex::DirCount);
            _render_state.status_message.clear();
            reconcile_directory_size_scan();
            update_render_menu();
            break;
        case kernels::KeyCode::Four:
            _render_state.options.toggle(OptionIndex::LocCount);
            _render_state.status_message.clear();
            reconcile_directory_size_scan();
            update_render_menu();
            break;
        case kernels::KeyCode::Five:
            _render_state.options.toggle(OptionIndex::Attributes);
            _render_state.status_message.clear();
            update_render_menu();
            break;
        case kernels::KeyCode::Six:
            _render_state.options.toggle(OptionIndex::Created);
            _render_state.status_message.clear();
            update_render_menu();
            break;
        case kernels::KeyCode::Seven:
            _render_state.options.toggle(OptionIndex::Modified);
            _render_state.status_message.clear();
            update_render_menu();
            break;
        case kernels::KeyCode::Eight:
            _render_state.options.toggle(OptionIndex::Preview);
            _render_state.status_message.clear();
            break;
        case kernels::KeyCode::Backslash:
            open_preview_zoom();
            break;
        default:
            break;
    }

    return MenuEvent{};
}

} // namespace arex
