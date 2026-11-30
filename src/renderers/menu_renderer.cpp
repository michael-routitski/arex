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

struct FormattedVariableMetadata {
    std::array<char, 96> text{};
    std::size_t length{0};
};

void append_variable_text(
    FormattedVariableMetadata& formatted,
    std::string_view text
) noexcept {
    if (text.size() <= formatted.text.size() - formatted.length) {
        std::memcpy(
            formatted.text.data() + formatted.length,
            text.data(),
            text.size()
        );
        formatted.length += text.size();
    }
}

void append_variable_uint(
    FormattedVariableMetadata& formatted,
    std::uint32_t value
) noexcept {
    char digits[16]{};
    char* digits_end = digits + sizeof(digits);
    const std::to_chars_result result =
        std::to_chars(digits, digits_end, value);
    if (result.ec != std::errc{}) {
        return;
    }
    append_variable_text(
        formatted,
        std::string_view(
            digits,
            static_cast<std::size_t>(result.ptr - digits)
        )
    );
}

void append_variable_field_separator(
    FormattedVariableMetadata& formatted,
    bool& has_field
) noexcept {
    if (has_field) {
        append_variable_text(formatted, ", ");
    } else {
        has_field = true;
    }
}

[[nodiscard]] bool append_variable_metadata(
    kernels::TerminalLine& line,
    const MenuItem& item,
    kernels::TerminalStyle style,
    kernels::TerminalForeground foreground
) noexcept {
    thread_local std::array<
        FormattedVariableMetadata,
        64
    > formatted_slots{};
    thread_local std::size_t formatted_slot{0};
    FormattedVariableMetadata& formatted =
        formatted_slots[formatted_slot];
    formatted_slot =
        (formatted_slot + 1) %
        formatted_slots.size();

    formatted.length = 0;
    append_variable_text(formatted, "   [");
    bool has_field = false;

    if (item.kind == ItemKind::File &&
        item.file_size_visible) {
        append_variable_field_separator(formatted, has_field);
        const FormattedSize size =
            format_size_fixed(item.file_size);
        append_variable_text(
            formatted,
            std::string_view(
                size.text.data(),
                size.length
            )
        );
    } else if (item.kind == ItemKind::Directory) {
        if (item.directory_size_status !=
            DirectorySizeStatus::None) {
            append_variable_field_separator(formatted, has_field);
            if (item.directory_size_status ==
                DirectorySizeStatus::Waiting) {
                append_variable_text(formatted, "...");
            } else {
                const FormattedSize size =
                    format_size_fixed(
                        item.directory_size
                    );
                append_variable_text(
                    formatted,
                    std::string_view(
                        size.text.data(),
                        size.length
                    )
                );
            }
        }

        if (item.directory_depth_status !=
            DirectorySizeStatus::None) {
            append_variable_field_separator(formatted, has_field);
            if (item.directory_depth_status ==
                DirectorySizeStatus::Waiting) {
                append_variable_text(formatted, "D:...");
            } else {
                append_variable_text(formatted, "D:");
                append_variable_uint(
                    formatted,
                    item.directory_max_depth
                );
            }
        }

        if (item.directory_count_status !=
            DirectorySizeStatus::None) {
            append_variable_field_separator(formatted, has_field);
            if (item.directory_count_status ==
                DirectorySizeStatus::Waiting) {
                append_variable_text(
                    formatted,
                    "D:... F:..."
                );
            } else {
                append_variable_text(formatted, "D:");
                append_variable_uint(
                    formatted,
                    item.directory_subdirectory_count
                );
                append_variable_text(formatted, " F:");
                append_variable_uint(
                    formatted,
                    item.directory_file_count
                );
            }
        }
    }

    if (!has_field) {
        return false;
    }
    append_variable_text(formatted, "]");
    append_segment(
        line,
        std::string_view(
            formatted.text.data(),
            formatted.length
        ),
        style,
        foreground
    );
    return true;
}

void append_immediate_metadata(
    kernels::TerminalLine& line,
    const MenuItem& item,
    kernels::TerminalForeground foreground
) noexcept {
    if (item.attributes_visible) {
        if (item.attributes[0] == '\0') {
            append_segment(line, "          ", kernels::TerminalStyle::Dim, foreground);
        } else {
        append_segment(
            line,
            std::string_view(
                item.attributes.data(),
                10
            ),
            kernels::TerminalStyle::Dim,
            foreground
        );
        }
        append_segment(line, "  ", kernels::TerminalStyle::Dim, foreground);
    }

    if (item.created_visible) {
        if (item.created_text[0] == '\0') {
            append_segment(line, "                ", kernels::TerminalStyle::Dim, foreground);
        } else {
        append_segment(
            line,
            std::string_view(
                item.created_text.data(),
                16
            ),
            kernels::TerminalStyle::Dim,
            foreground
        );
        }
        append_segment(line, "  ", kernels::TerminalStyle::Dim, foreground);
    }

    if (item.modified_visible) {
        if (item.modified_text[0] == '\0') {
            append_segment(line, "                ", kernels::TerminalStyle::Dim, foreground);
        } else {
        append_segment(
            line,
            std::string_view(
                item.modified_text.data(),
                16
            ),
            kernels::TerminalStyle::Dim,
            foreground
        );
        }
        append_segment(line, "  ", kernels::TerminalStyle::Dim, foreground);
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
                    item,
                    foreground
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
                    style,
                    foreground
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
                    item,
                    foreground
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
                    style,
                    foreground
                );
                break;
        }

        if (buffer.append(line)) {
            ++result.rendered_lines;
        }
    }

    return result;
}

} // namespace arex
