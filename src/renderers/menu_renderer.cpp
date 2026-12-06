#include <arex/renderers/menu_renderer.hpp>

#include <arex/terminal_canvas.hpp>
#include <arex/terminal_constants.hpp>
#include <arex/size_formatter.hpp>
#include <arex/renderers/size_viewer_renderer.hpp>

#include <algorithm>
#include <array>
#include <charconv>
#include <cstring>
#include <system_error>

namespace arex {

namespace {

void append_segment(
    kernels::TerminalLine& line,
    std::string_view text,
    kernels::TerminalStyle style,
    kernels::TerminalForeground foreground
) noexcept {
    if (line.segment_count < line.segments.size()) {
        line.segments[line.segment_count++] =
            kernels::TerminalTextSegment{
                .text = text,
                .style = style,
                .foreground = foreground
            };
    }
}

std::size_t utf8_sequence_size(
    std::string_view text,
    std::size_t offset
) noexcept {
    if (offset >= text.size()) {
        return 0;
    }
    const unsigned char first =
        static_cast<unsigned char>(text[offset]);
    if ((first & 0x80U) == 0) {
        return 1;
    }
    if ((first & 0xE0U) == 0xC0U) {
        return std::min<std::size_t>(
            terminal_constants::UTF8_TWO_BYTE_SEQUENCE,
            text.size() - offset
        );
    }
    if ((first & 0xF0U) == 0xE0U) {
        return std::min<std::size_t>(
            terminal_constants::UTF8_THREE_BYTE_SEQUENCE,
            text.size() - offset
        );
    }
    if ((first & 0xF8U) == 0xF0U) {
        return std::min<std::size_t>(
            terminal_constants::UTF8_FOUR_BYTE_SEQUENCE,
            text.size() - offset
        );
    }
    return 1;
}

std::size_t utf8_character_count(
    std::string_view text
) noexcept {
    std::size_t bytes = 0;
    std::size_t characters = 0;
    while (bytes < text.size()) {
        const std::size_t sequence_size =
            utf8_sequence_size(text, bytes);
        if (sequence_size == 0) {
            break;
        }
        bytes += sequence_size;
        ++characters;
    }
    return characters;
}

std::size_t utf8_prefix_bytes(
    std::string_view text,
    std::size_t character_count
) noexcept {
    std::size_t bytes = 0;
    std::size_t characters = 0;
    while (bytes < text.size() &&
           characters < character_count) {
        const std::size_t sequence_size =
            utf8_sequence_size(text, bytes);
        if (sequence_size == 0) {
            break;
        }
        bytes += sequence_size;
        ++characters;
    }
    return bytes;
}

void truncate_line_right(
    kernels::TerminalLine& line,
    std::size_t terminal_cols
) noexcept {
    if (terminal_cols == 0) {
        line.segment_count = 0;
        return;
    }

    std::size_t used = 0;
    for (std::size_t i = 0;
         i < line.segment_count;
         ++i) {
        kernels::TerminalTextSegment& segment =
            line.segments[i];
        const std::size_t repeat_count =
            segment.repeat_count;
        const std::size_t character_count =
            utf8_character_count(segment.text) *
            repeat_count;
        if (used >= terminal_cols) {
            line.segment_count = i;
            return;
        }
        if (used + character_count <= terminal_cols) {
            used += character_count;
            continue;
        }
        if (repeat_count > 1) {
            const std::size_t available =
                terminal_cols - used;
            segment.repeat_count =
                std::min(repeat_count, available);
            line.segment_count = i + 1;
            return;
        }

        const std::size_t available =
            terminal_cols - used;
        const std::size_t prefix_bytes =
            utf8_prefix_bytes(segment.text, available);
        if (prefix_bytes == 0) {
            line.segment_count = i;
            return;
        }
        segment.text =
            segment.text.substr(0, prefix_bytes);
        line.segment_count = i + 1;
        return;
    }
}

void append_middle_truncated(
    kernels::TerminalLine& line,
    std::string_view text,
    std::size_t maximum_width,
    kernels::TerminalStyle style,
    kernels::TerminalForeground foreground
) noexcept {
    if (maximum_width == 0) {
        return;
    }
    if (text.size() <= maximum_width) {
        append_segment(line, text, style, foreground);
        return;
    }
    if (maximum_width <
        terminal_constants::MIDDLE_TRUNCATION_ELLIPSIS_WIDTH) {
        append_segment(
            line,
            maximum_width == 1
                ? std::string_view(".")
                : std::string_view(".."),
            style,
            foreground
        );
        return;
    }

    std::size_t left_width =
        (maximum_width -
         terminal_constants::MIDDLE_TRUNCATION_ELLIPSIS_WIDTH) /
        terminal_constants::MIDDLE_TRUNCATION_SIDE_COUNT;
    std::size_t right_width =
        maximum_width -
        terminal_constants::MIDDLE_TRUNCATION_ELLIPSIS_WIDTH -
        left_width;
    while (left_width > 0 &&
           left_width < text.size() &&
           (static_cast<unsigned char>(text[left_width]) & 0xC0U)
               == 0x80U) {
        --left_width;
        ++right_width;
    }
    while (right_width > 0 &&
           (static_cast<unsigned char>(
               text[text.size() - right_width]
           ) & 0xC0U) == 0x80U) {
        --right_width;
        ++left_width;
    }

    append_segment(
        line,
        text.substr(0, left_width),
        style,
        foreground
    );
    append_segment(line, "...", style, foreground);
    append_segment(
        line,
        text.substr(text.size() - right_width, right_width),
        style,
        foreground
    );
}

void append_metadata_spaces(
    kernels::TerminalLine& line,
    std::size_t count,
    kernels::TerminalStyle style =
        kernels::TerminalStyle::Medium
) noexcept {
    if (count == 0 ||
        line.segment_count >= line.segments.size()) {
        return;
    }
    line.segments[line.segment_count++] =
        kernels::TerminalTextSegment{
            .text = " ",
            .style = style,
            .foreground =
                kernels::TerminalForeground::Default,
            .repeat_count = count
        };
}

void append_metadata_column(
    kernels::TerminalLine& line,
    std::string_view text,
    kernels::TerminalStyle style =
        kernels::TerminalStyle::Medium
) noexcept {
    if (line.segment_count >= line.segments.size()) {
        return;
    }
    constexpr std::size_t column_width =
        terminal_constants::TABLE_COLUMN_WIDTH;
    constexpr std::size_t metadata_slot_count =
        TerminalLineBuffer::capacity_value *
        terminal_constants::VARIABLE_METADATA_COLUMN_COUNT;
    thread_local std::array<
        std::array<char, column_width>,
        metadata_slot_count
    > metadata_slots{};
    thread_local std::size_t metadata_slot{0};
    std::array<char, column_width>& column =
        metadata_slots[metadata_slot];
    metadata_slot =
        (metadata_slot + 1) % metadata_slots.size();
    column.fill(' ');
    if (text.size() > column_width) {
        text = text.substr(text.size() - column_width);
    }
    const std::size_t text_start =
        column_width - text.size();
    std::memcpy(
        column.data() + text_start,
        text.data(),
        text.size()
    );
    line.segments[line.segment_count++] =
        kernels::TerminalTextSegment{
            .text = std::string_view(
                column.data(),
                column.size()
            ),
            .style = style,
            .foreground =
                kernels::TerminalForeground::Default
        };
}

void append_metadata_column_uint(
    kernels::TerminalLine& line,
    std::uint32_t value,
    kernels::TerminalStyle style =
        kernels::TerminalStyle::Medium
) noexcept {
    char digits[
        terminal_constants::METADATA_DIGITS_CAPACITY
    ]{};
    char* digits_end = digits + sizeof(digits);
    const std::to_chars_result result =
        std::to_chars(digits, digits_end, value);
    if (result.ec != std::errc{}) {
        append_metadata_column(line, "", style);
        return;
    }
    append_metadata_column(
        line,
        std::string_view(
            digits,
            static_cast<std::size_t>(result.ptr - digits)
        ),
        style
    );
}

[[nodiscard]] bool append_variable_metadata(
    kernels::TerminalLine& line,
    const MenuItem& item,
    kernels::TerminalStyle metadata_style,
    std::size_t,
    std::size_t,
    std::size_t loc_column_start,
    std::size_t,
    std::size_t
) noexcept {
    (void)loc_column_start;
    const bool has_metadata =
        (item.kind == ItemKind::File &&
         (item.file_size_visible ||
          item.file_loc_count_visible)) ||
        (item.kind == ItemKind::Directory &&
         (
             item.directory_size_status !=
                 DirectorySizeStatus::None ||
             item.directory_loc_status !=
                 DirectorySizeStatus::None ||
             item.directory_depth_status !=
                 DirectorySizeStatus::None ||
             item.directory_count_status !=
                 DirectorySizeStatus::None
         ));
    if (!has_metadata) {
        return false;
    }

    if (item.kind == ItemKind::File &&
        item.file_size_visible) {
        SizeViewerRenderer viewer;
        viewer.render(
            line,
            item.file_size,
            item.file_size_percentage,
            item.file_size_rank,
            SizeViewerMetric::Size,
            false,
            metadata_style
        );
    } else if (item.kind == ItemKind::Directory &&
               item.directory_size_status !=
                   DirectorySizeStatus::None) {
        if (item.directory_size_status ==
            DirectorySizeStatus::Waiting) {
            SizeViewerRenderer viewer;
            viewer.render(
                line,
                0,
                0,
                SizeViewerRank::Normal,
                SizeViewerMetric::Size,
                true,
                metadata_style
            );
        } else {
            SizeViewerRenderer viewer;
            viewer.render(
                line,
                item.directory_size,
                item.directory_size_percentage,
                item.directory_size_rank,
                SizeViewerMetric::Size,
                false,
                metadata_style
            );
        }
    } else {
        append_metadata_spaces(
            line,
            terminal_constants::VALUE_COLUMN_WIDTH,
            metadata_style
        );
    }

    if (item.kind == ItemKind::File &&
        item.file_loc_count_visible) {
        SizeViewerRenderer viewer;
        viewer.render(
            line,
            item.file_loc_count,
            item.file_loc_percentage,
            item.file_loc_rank,
            SizeViewerMetric::Loc,
            false,
            metadata_style
        );
    } else if (item.kind == ItemKind::Directory &&
               item.directory_loc_status ==
                   DirectorySizeStatus::Waiting) {
        SizeViewerRenderer viewer;
        viewer.render(
            line,
            0,
            0,
            SizeViewerRank::Normal,
            SizeViewerMetric::Loc,
            true,
            metadata_style
        );
    } else if (item.kind == ItemKind::Directory &&
               item.directory_loc_status ==
                   DirectorySizeStatus::Ready) {
        SizeViewerRenderer viewer;
        viewer.render(
            line,
            item.directory_loc_count,
            item.directory_loc_percentage,
            item.directory_loc_rank,
            SizeViewerMetric::Loc,
            false,
            metadata_style
        );
    } else {
        append_metadata_spaces(
            line,
            terminal_constants::VALUE_COLUMN_WIDTH,
            metadata_style
        );
    }

    if (item.kind == ItemKind::Directory &&
        item.directory_depth_status ==
            DirectorySizeStatus::Waiting) {
        append_metadata_column(
            line,
            "...",
            metadata_style
        );
    } else if (item.kind == ItemKind::Directory &&
               item.directory_depth_status ==
                   DirectorySizeStatus::Ready) {
        append_metadata_column_uint(
            line,
            item.directory_max_depth,
            metadata_style
        );
    } else {
        append_metadata_column(
            line,
            "",
            metadata_style
        );
    }

    if (item.kind == ItemKind::Directory &&
        item.directory_count_status ==
            DirectorySizeStatus::Waiting) {
        append_metadata_column(
            line,
            "...",
            metadata_style
        );
    } else if (item.kind == ItemKind::Directory &&
               item.directory_count_status ==
                   DirectorySizeStatus::Ready) {
        append_metadata_column_uint(
            line,
            item.directory_subdirectory_count,
            metadata_style
        );
    } else {
        append_metadata_column(
            line,
            "",
            metadata_style
        );
    }

    if (item.kind == ItemKind::Directory &&
        item.directory_count_status ==
            DirectorySizeStatus::Waiting) {
        append_metadata_column(
            line,
            "...",
            metadata_style
        );
    } else if (item.kind == ItemKind::Directory &&
               item.directory_count_status ==
                   DirectorySizeStatus::Ready) {
        append_metadata_column_uint(
            line,
            item.directory_file_count,
            metadata_style
        );
    } else {
        append_metadata_column(
            line,
            "",
            metadata_style
        );
    }

    return true;
}

[[nodiscard]] std::size_t fixed_metadata_width(
    const MenuItem& item
) noexcept {
    std::size_t width = 0;
    if (item.attributes_visible) {
        width += terminal_constants::ATTRIBUTE_COLUMN_SPACING;
    }
    if (item.created_visible) {
        width += terminal_constants::TIMESTAMP_COLUMN_SPACING;
    }
    if (item.modified_visible) {
        width += terminal_constants::TIMESTAMP_COLUMN_SPACING;
    }
    return width;
}

void append_fixed_metadata(
    kernels::TerminalLine& line,
    const MenuItem& item,
    std::size_t name_column_start,
    std::size_t size_column_start,
    kernels::TerminalStyle metadata_style
) noexcept {
    const std::size_t name_width =
        item.name_width;
    const std::size_t fixed_width =
        fixed_metadata_width(item);
    const std::size_t fixed_start =
        fixed_width <= size_column_start
            ? size_column_start - fixed_width
            : name_column_start;
    const std::size_t name_end =
        name_column_start + name_width;
    if (name_end < fixed_start) {
        append_metadata_spaces(
            line,
            fixed_start - name_end,
            metadata_style
        );
    }

    if (item.attributes_visible) {
        if (item.attributes[0] == '\0') {
            append_metadata_spaces(
                line,
                terminal_constants::ATTRIBUTE_COLUMN_WIDTH,
                metadata_style
            );
        } else {
            append_segment(
                line,
                std::string_view(
                    item.attributes.data(),
                    terminal_constants::ATTRIBUTE_COLUMN_WIDTH
                ),
                metadata_style,
                kernels::TerminalForeground::Default
            );
        }
        append_metadata_spaces(
            line,
            terminal_constants::FIXED_COLUMN_GAP,
            metadata_style
        );
    }

    if (item.created_visible) {
        if (item.created_text[0] == '\0') {
            append_metadata_spaces(
                line,
                terminal_constants::TIMESTAMP_COLUMN_WIDTH,
                metadata_style
            );
        } else {
            append_segment(
                line,
                std::string_view(
                    item.created_text.data(),
                    terminal_constants::TIMESTAMP_COLUMN_WIDTH
                ),
                metadata_style,
                kernels::TerminalForeground::Default
            );
        }
        append_metadata_spaces(
            line,
            terminal_constants::FIXED_COLUMN_GAP,
            metadata_style
        );
    }

    if (item.modified_visible) {
        if (item.modified_text[0] == '\0') {
            append_metadata_spaces(
                line,
                terminal_constants::TIMESTAMP_COLUMN_WIDTH,
                metadata_style
            );
        } else {
            append_segment(
                line,
                std::string_view(
                    item.modified_text.data(),
                    terminal_constants::TIMESTAMP_COLUMN_WIDTH
                ),
                metadata_style,
                kernels::TerminalForeground::Default
            );
        }
        append_metadata_spaces(
            line,
            terminal_constants::FIXED_COLUMN_GAP,
            metadata_style
        );
    }

}

struct MenuRowStyles {
    kernels::TerminalStyle directory_marker;
    kernels::TerminalStyle directory_name;
    kernels::TerminalStyle file_marker;
    kernels::TerminalStyle file_name;
    kernels::TerminalStyle metadata;
};

inline constexpr kernels::TerminalStyle
    DEFAULT_MENU_METADATA_STYLE =
        kernels::TerminalStyle::Medium;
inline constexpr kernels::TerminalStyle
    SELECTED_MENU_METADATA_STYLE =
        kernels::TerminalStyle::Full;

inline constexpr MenuRowStyles DEFAULT_MENU_ROW_STYLES{
    .directory_marker = kernels::TerminalStyle::MediumBold,
    .directory_name = kernels::TerminalStyle::MediumBold,
    .file_marker = kernels::TerminalStyle::Normal,
    .file_name = kernels::TerminalStyle::Normal,
    .metadata = DEFAULT_MENU_METADATA_STYLE
};

inline constexpr MenuRowStyles SELECTED_MENU_ROW_STYLES{
    .directory_marker = kernels::TerminalStyle::Bold,
    .directory_name = kernels::TerminalStyle::Bold,
    .file_marker = kernels::TerminalStyle::Bold,
    .file_name = kernels::TerminalStyle::Bold,
    .metadata = SELECTED_MENU_METADATA_STYLE
};

inline constexpr MenuRowStyles DIM_MENU_ROW_STYLES{
    .directory_marker = kernels::TerminalStyle::DimBold,
    .directory_name = kernels::TerminalStyle::DimBold,
    .file_marker = kernels::TerminalStyle::Dim,
    .file_name = kernels::TerminalStyle::Dim,
    .metadata = kernels::TerminalStyle::Dim
};

inline constexpr MenuRowStyles DIMMER_MENU_ROW_STYLES{
    .directory_marker = kernels::TerminalStyle::DimmerBold,
    .directory_name = kernels::TerminalStyle::DimmerBold,
    .file_marker = kernels::TerminalStyle::Dimmer,
    .file_name = kernels::TerminalStyle::Dimmer,
    .metadata = kernels::TerminalStyle::Dimmer
};

[[nodiscard]] MenuRowStyles menu_row_styles(
    kernels::TerminalStyle row_style
) noexcept {
    switch (row_style) {
        case kernels::TerminalStyle::Bold:
            return SELECTED_MENU_ROW_STYLES;
        case kernels::TerminalStyle::Dim:
            return DIM_MENU_ROW_STYLES;
        case kernels::TerminalStyle::Dimmer:
            return DIMMER_MENU_ROW_STYLES;
        case kernels::TerminalStyle::Full:
            return SELECTED_MENU_ROW_STYLES;
        case kernels::TerminalStyle::Medium:
        case kernels::TerminalStyle::MediumBold:
        case kernels::TerminalStyle::Normal:
        case kernels::TerminalStyle::DimBold:
        case kernels::TerminalStyle::DimmerBold:
            break;
    }
    return DEFAULT_MENU_ROW_STYLES;
}

kernels::TerminalStyle menu_style(
    std::size_t index,
    std::size_t start,
    std::size_t end,
    std::size_t total,
    std::size_t selected,
    bool overflow
) noexcept {
    if (selected == index) {
        return kernels::TerminalStyle::Bold;
    }
    if (overflow && start > 0 && index == start) {
        return kernels::TerminalStyle::Dimmer;
    }
    if (overflow && start > 0 && index == start + 1) {
        return kernels::TerminalStyle::Dim;
    }
    if (overflow && end < total && index + 1 == end) {
        return kernels::TerminalStyle::Dimmer;
    }
    if (overflow && end < total &&
        index +
            terminal_constants::MENU_DIMMED_BOUNDARY_ROWS ==
            end) {
        return kernels::TerminalStyle::Dim;
    }
    return kernels::TerminalStyle::Normal;
}

} // namespace

MenuRenderResult MenuRenderer::render(
    TerminalLineBuffer& buffer,
    std::span<const MenuItem> menu_items,
    std::size_t selected_index,
    std::size_t menu_height,
    bool start_override,
    std::size_t requested_start,
    std::size_t terminal_cols
) noexcept {
    return render(
        buffer,
        menu_items,
        selected_index,
        menu_height,
        start_override,
        requested_start,
        terminal_cols,
        0
    );
}

MenuRenderResult MenuRenderer::render(
    TerminalLineBuffer& buffer,
    std::span<const MenuItem> menu_items,
    std::size_t selected_index,
    std::size_t menu_height,
    bool start_override,
    std::size_t requested_start,
    std::size_t terminal_cols,
    std::size_t longest_name
) noexcept {
    std::size_t name_column_start =
        terminal_constants::PREFIX_MARKER_WIDTH;
    std::size_t fixed_width = 0;
    for (const MenuItem& item : menu_items) {
        if (item.kind == ItemKind::Action) {
            continue;
        }
        fixed_width = fixed_metadata_width(item);
        break;
    }
    constexpr std::size_t column_width =
        terminal_constants::TABLE_COLUMN_WIDTH;
    const std::size_t name_width =
        longest_name >
            terminal_constants::MINIMUM_NAME_WIDTH
            ? longest_name
            : terminal_constants::MINIMUM_NAME_WIDTH;
    const std::size_t size_column_start =
        name_column_start +
        name_width +
        terminal_constants::NAME_METADATA_GAP +
        fixed_width;
    const std::size_t loc_column_start =
        size_column_start +
        terminal_constants::VALUE_COLUMN_WIDTH;
    const std::size_t depth_column_start =
        loc_column_start +
        terminal_constants::VALUE_COLUMN_WIDTH;
    const std::size_t dirs_column_start =
        depth_column_start + column_width;
    const std::size_t files_column_start =
        dirs_column_start + column_width;
    return render(
        buffer,
        menu_items,
        selected_index,
        menu_height,
        start_override,
        requested_start,
        terminal_cols,
        name_column_start,
        size_column_start,
        loc_column_start,
        depth_column_start,
        dirs_column_start,
        files_column_start
    );
}

MenuRenderResult MenuRenderer::render(
    TerminalLineBuffer& buffer,
    std::span<const MenuItem> menu_items,
    std::size_t selected_index,
    std::size_t menu_height,
    bool start_override,
    std::size_t requested_start,
    std::size_t terminal_cols,
    std::size_t name_column_start,
    std::size_t size_column_start,
    std::size_t depth_column_start,
    std::size_t dirs_column_start,
    std::size_t files_column_start
) noexcept {
    const std::size_t loc_column_start =
        size_column_start +
        terminal_constants::VALUE_COLUMN_WIDTH;
    return render(
        buffer,
        menu_items,
        selected_index,
        menu_height,
        start_override,
        requested_start,
        terminal_cols,
        name_column_start,
        size_column_start,
        loc_column_start,
        depth_column_start,
        dirs_column_start,
        files_column_start
    );
}

MenuRenderResult MenuRenderer::render(
    TerminalLineBuffer& buffer,
    std::span<const MenuItem> menu_items,
    std::size_t selected_index,
    std::size_t menu_height,
    bool start_override,
    std::size_t requested_start,
    std::size_t terminal_cols,
    std::size_t name_column_start,
    std::size_t size_column_start,
    std::size_t loc_column_start,
    std::size_t,
    std::size_t,
    std::size_t
) noexcept {
    MenuRenderResult result{};
    const std::size_t total = menu_items.size();
    if (total == 0 || menu_height == 0) {
        _viewport_start = 0;
        result.viewport = MenuViewport{};
        return result;
    }

    std::size_t start = 0;
    std::size_t end = total;
    const bool overflow = total > menu_height;
    if (overflow) {
        constexpr std::size_t edge_distance =
            terminal_constants::MENU_EDGE_DISTANCE;
        constexpr std::size_t dimmed_boundary_rows =
            terminal_constants::MENU_DIMMED_BOUNDARY_ROWS;
        const std::size_t maximum_start = total - menu_height;
        if (start_override) {
            start = std::min(requested_start, maximum_start);
        } else {
            start = std::min(_viewport_start, maximum_start);
            if (selected_index <= edge_distance - 1) {
                start = 0;
            } else if (selected_index >= total - edge_distance) {
                start = maximum_start;
            } else if (start > 0 &&
                       selected_index <= start + edge_distance - 1) {
                --start;
            } else if (start + menu_height < total &&
                       selected_index >=
                           start + menu_height - edge_distance) {
                start = std::min(
                    maximum_start,
                    selected_index -
                        (menu_height - edge_distance) +
                        dimmed_boundary_rows - 1
                );
            }
        }
        end = std::min(total, start + menu_height);
    }

    _viewport_start = start;
    result.viewport = MenuViewport{
        .start = start,
        .end = end
    };

    for (std::size_t i = start; i < end; ++i) {
        const MenuItem& item = menu_items[i];
        const bool selected =
            selected_index < total && i == selected_index;
        const kernels::TerminalStyle style =
            menu_style(
                i,
                start,
                end,
                total,
                selected ? i : total,
                overflow
            );
        const MenuRowStyles row_styles =
            menu_row_styles(style);

        kernels::TerminalForeground foreground =
            kernels::TerminalForeground::Default;
        kernels::TerminalLine line{
            .segments = {},
            .segment_count = 0,
            .selected = selected
        };
        append_segment(
            line,
            selected
                ? terminal_constants::SELECTED_PREFIX
                : terminal_constants::UNSELECTED_PREFIX,
            kernels::TerminalStyle::Normal,
            foreground
        );

        switch (item.kind) {
            case ItemKind::Action: {
                const std::string_view label =
                    item.action_label.empty()
                        ? terminal_constants::ACTION_LABEL
                        : item.action_label;
                append_segment(
                    line,
                    label,
                    style,
                    item.action_label_foreground
                );
                const std::size_t prefix_width =
                    terminal_constants::UNSELECTED_PREFIX.size() +
                    label.size();
                const std::size_t available =
                    terminal_cols > prefix_width
                        ? terminal_cols - prefix_width
                        : 0;
                append_middle_truncated(
                    line,
                    item.name,
                    available,
                    style,
                    item.action_name_foreground
                );
                break;
            }
            case ItemKind::Directory: {
                foreground = kernels::TerminalForeground::Cyan;
                append_segment(
                    line,
                    terminal_constants::DIRNAME_LABEL,
                    row_styles.directory_marker,
                    foreground
                );
                append_segment(
                    line,
                    item.name,
                    row_styles.directory_name,
                    foreground
                );
                append_fixed_metadata(
                    line,
                    item,
                    name_column_start,
                    size_column_start,
                    row_styles.metadata
                );
                (void)append_variable_metadata(
                    line,
                    item,
                    row_styles.metadata,
                    name_column_start,
                    size_column_start,
                    loc_column_start,
                    0,
                    0
                );
                break;
            }
            case ItemKind::File:
            default:
                foreground = kernels::TerminalForeground::Green;
                append_segment(
                    line,
                    terminal_constants::FILENAME_LABEL,
                    row_styles.file_marker,
                    foreground
                );
                append_segment(
                    line,
                    item.name,
                    row_styles.file_name,
                    foreground
                );
                append_fixed_metadata(
                    line,
                    item,
                    name_column_start,
                    size_column_start,
                    row_styles.metadata
                );
                (void)append_variable_metadata(
                    line,
                    item,
                    row_styles.metadata,
                    name_column_start,
                    size_column_start,
                    loc_column_start,
                    0,
                    0
                );
                break;
        }

        truncate_line_right(line, terminal_cols);
        if (buffer.append(line)) {
            ++result.rendered_lines;
        }
    }

    return result;
}

} // namespace arex
