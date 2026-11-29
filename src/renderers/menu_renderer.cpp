#include <arex/renderers/menu_renderer.hpp>

#include <arex/terminal_canvas.hpp>
#include <arex/terminal_constants.hpp>
#include <arex/size_formatter.hpp>

#include <algorithm>
#include <array>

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

void append_directory_size(
    kernels::TerminalLine& line,
    const MenuItem& item,
    kernels::TerminalStyle style,
    kernels::TerminalForeground foreground
) noexcept {
    if (item.directory_size_status ==
        DirectorySizeStatus::Waiting) {
        append_segment(
            line,
            terminal_constants::WAITING_DIR_SIZE_LABEL,
            style,
            foreground
        );
        return;
    }
    if (item.directory_size_status !=
        DirectorySizeStatus::Ready) {
        return;
    }

    thread_local std::array<
        FormattedSize,
        64
    > formatted_slots{};
    thread_local std::size_t formatted_slot{0};
    FormattedSize& formatted =
        formatted_slots[formatted_slot];
    formatted_slot =
        (formatted_slot + 1) %
        formatted_slots.size();

    formatted =
        format_size_fixed(item.directory_size);
    append_segment(
        line,
        "[",
        style,
        foreground
    );
    append_segment(
        line,
        std::string_view(
            formatted.text.data(),
            formatted.length
        ),
        style,
        foreground
    );
    append_segment(
        line,
        "] ",
        style,
        foreground
    );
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
            case ItemKind::Directory:
                foreground = kernels::TerminalForeground::Cyan;
                append_segment(
                    line,
                    terminal_constants::DIRNAME_LABEL,
                    style,
                    foreground
                );
                append_directory_size(
                    line,
                    item,
                    style,
                    foreground
                );
                append_segment(
                    line,
                    item.name,
                    style,
                    foreground
                );
                append_segment(line, "/", style, foreground);
                break;
            case ItemKind::File:
            default:
                foreground = kernels::TerminalForeground::Green;
                append_segment(
                    line,
                    terminal_constants::FILENAME_LABEL,
                    style,
                    foreground
                );
                append_segment(
                    line,
                    item.name,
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
