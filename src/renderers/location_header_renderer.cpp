#include <arex/renderers/location_header_renderer.hpp>

#include <arex/terminal_constants.hpp>

#include <algorithm>
#include <cstring>

namespace arex {

namespace {

void write_right_aligned_header(
    std::array<
        char,
        terminal_constants::RENDER_TEXT_BUFFER_CAPACITY
    >& table,
    std::size_t column_start,
    std::string_view label,
    std::size_t column_width
) noexcept {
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
    constexpr std::size_t text_start = 0;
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
    constexpr std::size_t column_width =
        terminal_constants::TABLE_COLUMN_WIDTH;
    std::size_t fixed_width = 0;
    if (state.is_enabled(OptionIndex::Attributes)) {
        fixed_width +=
            terminal_constants::ATTRIBUTE_COLUMN_SPACING;
    }
    if (state.is_enabled(OptionIndex::Created)) {
        fixed_width +=
            terminal_constants::TIMESTAMP_COLUMN_SPACING;
    }
    if (state.is_enabled(OptionIndex::Modified)) {
        fixed_width +=
            terminal_constants::TIMESTAMP_COLUMN_SPACING;
    }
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
        current_path,
        terminal_cols,
        state,
        name_column_start,
        size_column_start,
        loc_column_start,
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
    std::size_t loc_column_start,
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
    if (name_column_start < terminal_cols &&
        name_column_start +
                terminal_constants::NAME_HEADER_WIDTH <=
            _table_text.size()) {
        std::memcpy(
            _table_text.data() + name_column_start,
            "NAME",
            terminal_constants::NAME_HEADER_WIDTH
        );
        table_size =
            std::max(
                table_size,
                name_column_start +
                    terminal_constants::NAME_HEADER_WIDTH
            );
    }

    std::size_t fixed_width = 0;
    if (state.is_enabled(OptionIndex::Attributes)) {
        fixed_width +=
            terminal_constants::ATTRIBUTE_COLUMN_SPACING;
    }
    if (state.is_enabled(OptionIndex::Created)) {
        fixed_width +=
            terminal_constants::TIMESTAMP_COLUMN_SPACING;
    }
    if (state.is_enabled(OptionIndex::Modified)) {
        fixed_width +=
            terminal_constants::TIMESTAMP_COLUMN_SPACING;
    }
    const std::size_t fixed_start =
        fixed_width <= size_column_start
            ? size_column_start - fixed_width
            : name_column_start;
    std::size_t fixed_column = fixed_start;

    if (state.is_enabled(OptionIndex::Attributes) &&
        fixed_column < terminal_cols &&
        fixed_column +
                terminal_constants::ATTR_HEADER_WIDTH <=
            _table_text.size()) {
        std::memcpy(
            _table_text.data() + fixed_column,
            "ATTR",
            terminal_constants::ATTR_HEADER_WIDTH
        );
        fixed_column +=
            terminal_constants::ATTRIBUTE_COLUMN_SPACING;
        table_size =
            std::max(table_size, fixed_column);
    }

    if (state.is_enabled(OptionIndex::Created) &&
        fixed_column < terminal_cols &&
        fixed_column +
                terminal_constants::CREATED_HEADER_WIDTH <=
            _table_text.size()) {
        std::memcpy(
            _table_text.data() + fixed_column,
            "CREATED",
            terminal_constants::CREATED_HEADER_WIDTH
        );
        fixed_column +=
            terminal_constants::TIMESTAMP_COLUMN_SPACING;
        table_size =
            std::max(table_size, fixed_column);
    }

    if (state.is_enabled(OptionIndex::Modified) &&
        fixed_column < terminal_cols &&
        fixed_column +
                terminal_constants::UPDATED_HEADER_WIDTH <=
            _table_text.size()) {
        std::memcpy(
            _table_text.data() + fixed_column,
            "UPDATED",
            terminal_constants::UPDATED_HEADER_WIDTH
        );
        fixed_column +=
            terminal_constants::TIMESTAMP_COLUMN_SPACING;
        table_size =
            std::max(table_size, fixed_column);
    }

    if (table_size < terminal_cols) {
        constexpr std::size_t column_width =
            terminal_constants::TABLE_COLUMN_WIDTH;

        if (state.is_enabled(OptionIndex::Size)) {
            write_right_aligned_header(
                _table_text,
                size_column_start,
                "SIZE",
                terminal_constants::VALUE_COLUMN_WIDTH
            );
        }
        if (state.is_enabled(OptionIndex::LocCount)) {
            write_right_aligned_header(
                _table_text,
                loc_column_start,
                "LOC",
                terminal_constants::VALUE_COLUMN_WIDTH
            );
        }
        if (state.is_enabled(OptionIndex::DirDepth)) {
            write_right_aligned_header(
                _table_text,
                depth_column_start,
                "DEPTH",
                terminal_constants::TABLE_COLUMN_WIDTH
            );
        }
        if (state.is_enabled(OptionIndex::DirCount)) {
            write_right_aligned_header(
                _table_text,
                dirs_column_start,
                "DIRS",
                terminal_constants::TABLE_COLUMN_WIDTH
            );
            write_right_aligned_header(
                _table_text,
                files_column_start,
                "FILES",
                terminal_constants::TABLE_COLUMN_WIDTH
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
    return buffer.append(table_line)
        ? terminal_constants::LOCATION_HEADER_ROWS
        : 1;
}

} // namespace arex
