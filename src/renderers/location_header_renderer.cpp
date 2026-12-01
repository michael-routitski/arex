#include <arex/renderers/location_header_renderer.hpp>

#include <arex/terminal_constants.hpp>

#include <algorithm>
#include <cstring>

namespace arex {

namespace {

void write_right_aligned_header(
    std::array<char, 256>& table,
    std::size_t column_start,
    std::string_view label
) noexcept {
    constexpr std::size_t column_width = 8;
    if (column_start >= table.size()) {
        return;
    }
    const std::size_t available =
        std::min(
            column_width,
            table.size() - column_start
        );
    const std::size_t text_size =
        std::min(label.size(), available);
    const std::size_t text_start =
        available >= text_size
            ? available - text_size
            : std::size_t{0};
    std::memcpy(
        table.data() + column_start + text_start,
        label.data(),
        text_size
    );
}

} // namespace

std::size_t LocationHeaderRenderer::render(
    TerminalLineBuffer& buffer,
    std::string_view current_path,
    std::size_t terminal_cols
) noexcept {
    return render(
        buffer,
        current_path,
        terminal_cols,
        OptionsState{},
        0
    );
}

std::size_t LocationHeaderRenderer::render(
    TerminalLineBuffer& buffer,
    std::string_view current_path,
    std::size_t terminal_cols,
    const OptionsState& state
) noexcept {
    return render(
        buffer,
        current_path,
        terminal_cols,
        state,
        0
    );
}

std::size_t LocationHeaderRenderer::render(
    TerminalLineBuffer& buffer,
    std::string_view current_path,
    std::size_t terminal_cols,
    const OptionsState& state,
    std::size_t longest_name
) noexcept {
    const std::size_t name_column_start =
        state.name_column_start();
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
        current_path,
        terminal_cols,
        state,
        name_column_start,
        size_column_start,
        depth_column_start,
        dirs_column_start,
        files_column_start
    );
}

std::size_t LocationHeaderRenderer::render(
    TerminalLineBuffer& buffer,
    std::string_view current_path,
    std::size_t terminal_cols,
    const OptionsState& state,
    std::size_t name_column_start,
    std::size_t size_column_start,
    std::size_t depth_column_start,
    std::size_t dirs_column_start,
    std::size_t files_column_start
) noexcept {
    if (terminal_cols == 0) {
        return 0;
    }

    std::fill(_path_text.begin(), _path_text.end(), '\0');
    std::fill(_table_text.begin(), _table_text.end(), ' ');
    std::size_t line_size = 0;

    const std::size_t label_size =
        std::min(
            terminal_constants::LOCATION_LABEL.size(),
            terminal_cols
        );
    std::memcpy(
        _path_text.data(),
        terminal_constants::LOCATION_LABEL.data(),
        label_size
    );
    line_size += label_size;

    if (line_size < terminal_cols) {
        const std::size_t available =
            std::min(
                terminal_cols - line_size,
                current_path.size()
            );
        std::memcpy(
            _path_text.data() + line_size,
            current_path.data(),
            available
        );
        line_size += available;
    }

    const std::size_t displayed_size =
        std::min(line_size, _path_text.size());
    kernels::TerminalLine path_line{
        .segments = {
            kernels::TerminalTextSegment{
                .text = std::string_view(
                    _path_text.data(),
                    displayed_size
                ),
                .style = kernels::TerminalStyle::Normal,
                .foreground = kernels::TerminalForeground::Default
            }
        },
        .segment_count = 1,
        .selected = false,
        .background = kernels::TerminalBackground::DarkGrey
    };
    if (!buffer.append(path_line)) {
        return 0;
    }

    std::size_t table_size = 0;
    constexpr std::size_t menu_offset = 10;
    if (menu_offset <= terminal_cols &&
        table_size + menu_offset <= _table_text.size()) {
        std::fill(
            _table_text.begin(),
            _table_text.begin() +
                static_cast<std::ptrdiff_t>(menu_offset),
            ' '
        );
        table_size = menu_offset;
    }

    if (state.is_enabled(OptionIndex::Attributes) &&
        table_size < terminal_cols &&
        table_size + 4 <= _table_text.size()) {
        std::memcpy(
            _table_text.data() + table_size,
            "ATTR",
            4
        );
        table_size += 12;
    }

    if (state.is_enabled(OptionIndex::Created) &&
        table_size < terminal_cols &&
        table_size + 7 <= _table_text.size()) {
        std::memcpy(
            _table_text.data() + table_size,
            "CREATED",
            7
        );
        table_size += 18;
    }

    if (state.is_enabled(OptionIndex::Modified) &&
        table_size < terminal_cols &&
        table_size + 7 <= _table_text.size()) {
        std::memcpy(
            _table_text.data() + table_size,
            "UPDATED",
            7
        );
        table_size += 18;
    }

    if (table_size < terminal_cols &&
        table_size + 4 <= _table_text.size()) {
        if (name_column_start > table_size &&
            name_column_start <= terminal_cols &&
            name_column_start + 4 <= _table_text.size()) {
            table_size = name_column_start;
        }
        std::memcpy(
            _table_text.data() + table_size,
            "NAME",
            4
        );
        table_size += 4;
        constexpr std::size_t column_width = 8;

        if (state.is_enabled(OptionIndex::Size)) {
            write_right_aligned_header(
                _table_text,
                size_column_start,
                "SIZE"
            );
        }
        if (state.is_enabled(OptionIndex::DirDepth)) {
            write_right_aligned_header(
                _table_text,
                depth_column_start,
                "DEPTH"
            );
        }
        if (state.is_enabled(OptionIndex::DirCount)) {
            write_right_aligned_header(
                _table_text,
                dirs_column_start,
                "DIRS"
            );
            write_right_aligned_header(
                _table_text,
                files_column_start,
                "FILES"
            );
        }

        table_size =
            std::max(
                table_size,
                std::min(
                    terminal_cols,
                    files_column_start + column_width
                )
            );
    }

    const std::size_t table_display_size =
        std::min(table_size, terminal_cols);
    kernels::TerminalLine table_line{
        .segments = {
            kernels::TerminalTextSegment{
                .text = std::string_view(
                    _table_text.data(),
                    table_display_size
                ),
                .style = kernels::TerminalStyle::Dim,
                .foreground = kernels::TerminalForeground::Default
            }
        },
        .segment_count =
            table_display_size == 0
                ? std::size_t{0}
                : std::size_t{1},
        .selected = false,
        .background = kernels::TerminalBackground::DarkGrey
    };
    return buffer.append(table_line) ? 2 : 1;
}

} // namespace arex
