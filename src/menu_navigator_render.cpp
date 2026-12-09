#include <arex/menu_navigator.hpp>

#include <algorithm>
#include <limits>
#include <arex/terminal_constants.hpp>

namespace arex {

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
            if (_render_state.options.is_enabled(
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
                    metadata->loc_ready != 0) {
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

} // namespace arex
