#include <arex/renderers/menu_renderer.hpp>

#include <arex/terminal_canvas.hpp>
#include <arex/terminal_constants.hpp>
#include <arex/size_formatter.hpp>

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
        return std::min<std::size_t>(2, text.size() - offset);
    }
    if ((first & 0xF0U) == 0xE0U) {
        return std::min<std::size_t>(3, text.size() - offset);
    }
    if ((first & 0xF8U) == 0xF0U) {
        return std::min<std::size_t>(4, text.size() - offset);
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
    if (maximum_width < 3) {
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

    std::size_t left_width = (maximum_width - 3) / 2;
    std::size_t right_width =
        maximum_width - 3 - left_width;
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
    std::size_t count
) noexcept {
    if (count == 0 ||
        line.segment_count >= line.segments.size()) {
        return;
    }
    line.segments[line.segment_count++] =
        kernels::TerminalTextSegment{
            .text = " ",
            .style = kernels::TerminalStyle::Dim,
            .foreground =
                kernels::TerminalForeground::Default,
            .repeat_count = count
        };
}

void append_metadata_column(
    kernels::TerminalLine& line,
    std::string_view text
) noexcept {
    if (line.segment_count >= line.segments.size()) {
        return;
    }
    constexpr std::size_t column_width = 8;
    thread_local std::array<
        std::array<char, column_width>,
        64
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
            .style = kernels::TerminalStyle::Dim,
            .foreground =
                kernels::TerminalForeground::Default
        };
}

void append_metadata_column_uint(
    kernels::TerminalLine& line,
    std::uint32_t value
) noexcept {
    char digits[16]{};
    char* digits_end = digits + sizeof(digits);
    const std::to_chars_result result =
        std::to_chars(digits, digits_end, value);
    if (result.ec != std::errc{}) {
        append_metadata_column(line, "");
        return;
    }
    append_metadata_column(
        line,
        std::string_view(
            digits,
            static_cast<std::size_t>(result.ptr - digits)
        )
    );
}

[[nodiscard]] bool append_variable_metadata(
    kernels::TerminalLine& line,
    const MenuItem& item,
    std::size_t name_column_start,
    std::size_t size_column_start,
    std::size_t,
    std::size_t,
    std::size_t
) noexcept {
    const bool has_metadata =
        (item.kind == ItemKind::File &&
         item.file_size_visible) ||
        (item.kind == ItemKind::Directory &&
         (
             item.directory_size_status !=
                 DirectorySizeStatus::None ||
             item.directory_depth_status !=
                 DirectorySizeStatus::None ||
             item.directory_count_status !=
                 DirectorySizeStatus::None
         ));
    if (!has_metadata) {
        return false;
    }

    const std::size_t name_width =
        item.name_width +
        (item.kind == ItemKind::Directory ? 1 : 0);
    const std::size_t name_end =
        name_column_start + name_width;
    if (name_end < size_column_start) {
        append_metadata_spaces(
            line,
            size_column_start - name_end
        );
    }

    if (item.kind == ItemKind::File &&
        item.file_size_visible) {
        const FormattedSize size =
            format_size_fixed(item.file_size);
        append_metadata_column(
            line,
            std::string_view(
                size.text.data(),
                size.length
            )
        );
    } else if (item.kind == ItemKind::Directory &&
               item.directory_size_status !=
                   DirectorySizeStatus::None) {
        if (item.directory_size_status ==
            DirectorySizeStatus::Waiting) {
            append_metadata_column(line, "...");
        } else {
            const FormattedSize size =
                format_size_fixed(item.directory_size);
            append_metadata_column(
                line,
                std::string_view(
                    size.text.data(),
                    size.length
                )
            );
        }
    } else {
        append_metadata_column(line, "");
    }

    if (item.kind == ItemKind::Directory &&
        item.directory_depth_status ==
            DirectorySizeStatus::Waiting) {
        append_metadata_column(line, "...");
    } else if (item.kind == ItemKind::Directory &&
               item.directory_depth_status ==
                   DirectorySizeStatus::Ready) {
        append_metadata_column_uint(
            line,
            item.directory_max_depth
        );
    } else {
        append_metadata_column(line, "");
    }

    if (item.kind == ItemKind::Directory &&
        item.directory_count_status ==
            DirectorySizeStatus::Waiting) {
        append_metadata_column(line, "...");
    } else if (item.kind == ItemKind::Directory &&
               item.directory_count_status ==
                   DirectorySizeStatus::Ready) {
        append_metadata_column_uint(
            line,
            item.directory_subdirectory_count
        );
    } else {
        append_metadata_column(line, "");
    }

    if (item.kind == ItemKind::Directory &&
        item.directory_count_status ==
            DirectorySizeStatus::Waiting) {
        append_metadata_column(line, "...");
    } else if (item.kind == ItemKind::Directory &&
               item.directory_count_status ==
                   DirectorySizeStatus::Ready) {
        append_metadata_column_uint(
            line,
            item.directory_file_count
        );
    } else {
        append_metadata_column(line, "");
    }

    return true;
}

void append_immediate_metadata(
    kernels::TerminalLine& line,
    const MenuItem& item
) noexcept {
    if (item.attributes_visible) {
        if (item.attributes[0] == '\0') {
            append_segment(
                line,
                "          ",
                kernels::TerminalStyle::Dim,
                kernels::TerminalForeground::Default
            );
        } else {
        append_segment(
            line,
            std::string_view(
                item.attributes.data(),
                10
            ),
            kernels::TerminalStyle::Dim,
            kernels::TerminalForeground::Default
        );
        }
        append_segment(
            line,
            "  ",
            kernels::TerminalStyle::Dim,
            kernels::TerminalForeground::Default
        );
    }

    if (item.created_visible) {
        if (item.created_text[0] == '\0') {
            append_segment(
                line,
                "                ",
                kernels::TerminalStyle::Dim,
                kernels::TerminalForeground::Default
            );
        } else {
        append_segment(
            line,
            std::string_view(
                item.created_text.data(),
                16
            ),
            kernels::TerminalStyle::Dim,
            kernels::TerminalForeground::Default
        );
        }
        append_segment(
            line,
            "  ",
            kernels::TerminalStyle::Dim,
            kernels::TerminalForeground::Default
        );
    }

    if (item.modified_visible) {
        if (item.modified_text[0] == '\0') {
            append_segment(
                line,
                "                ",
                kernels::TerminalStyle::Dim,
                kernels::TerminalForeground::Default
            );
        } else {
        append_segment(
            line,
            std::string_view(
                item.modified_text.data(),
                16
            ),
            kernels::TerminalStyle::Dim,
            kernels::TerminalForeground::Default
        );
        }
        append_segment(
            line,
            "  ",
            kernels::TerminalStyle::Dim,
            kernels::TerminalForeground::Default
        );
    }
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
    if (overflow && end < total && index + 2 == end) {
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
    std::size_t name_column_start = 10;
    for (const MenuItem& item : menu_items) {
        if (item.kind == ItemKind::Action) {
            continue;
        }
        if (item.attributes_visible) {
            name_column_start += 12;
        }
        if (item.created_visible) {
            name_column_start += 18;
        }
        if (item.modified_visible) {
            name_column_start += 18;
        }
        break;
    }
    constexpr std::size_t column_width = 8;
    const std::size_t size_column_start =
        name_column_start + longest_name + 2;
    const std::size_t depth_column_start =
        size_column_start + column_width;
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
        constexpr std::size_t edge_distance = 3;
        constexpr std::size_t dimmed_boundary_rows = 2;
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
                    style,
                    foreground
                );
                append_segment(line, " ", style, foreground);
                append_immediate_metadata(
                    line,
                    item
                );
                append_segment(
                    line,
                    item.name,
                    style,
                    foreground
                );
                append_segment(line, "/", style, foreground);
                (void)append_variable_metadata(
                    line,
                    item,
                    name_column_start,
                    size_column_start,
                    0,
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
                    style,
                    foreground
                );
                append_immediate_metadata(
                    line,
                    item
                );
                append_segment(
                    line,
                    item.name,
                    style,
                    foreground
                );
                (void)append_variable_metadata(
                    line,
                    item,
                    name_column_start,
                    size_column_start,
                    0,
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
