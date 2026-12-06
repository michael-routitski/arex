#include <arex/terminal_canvas.hpp>

#include <algorithm>
#include <span>

namespace arex {

TerminalCanvas::TerminalCanvas() {
}

TerminalCanvas::TerminalCanvas(
    TerminalCanvas&& other
) noexcept
    : _line_buffer(std::move(other._line_buffer)),
      _terminal_kernel(std::move(other._terminal_kernel)),
      _options_header_renderer(
          std::move(other._options_header_renderer)
      ),
      _options_menu_header_renderer(
          std::move(other._options_menu_header_renderer)
      ),
      _location_header_renderer(
          std::move(other._location_header_renderer)
      ),
      _preview_header_renderer(
          std::move(other._preview_header_renderer)
      ),
      _preview_renderer(std::move(other._preview_renderer)),
      _menu_renderer(std::move(other._menu_renderer)),
      _terminal_input_renderer(
          std::move(other._terminal_input_renderer)
      ),
      _options_renderer(std::move(other._options_renderer)) {
}

TerminalCanvas& TerminalCanvas::operator=(
    TerminalCanvas&& other
) noexcept {
    if (this != &other) {
        leave_alternate_screen();
        _line_buffer = std::move(other._line_buffer);
        _terminal_kernel = std::move(other._terminal_kernel);
        _options_header_renderer =
            std::move(other._options_header_renderer);
        _options_menu_header_renderer =
            std::move(other._options_menu_header_renderer);
        _location_header_renderer =
            std::move(other._location_header_renderer);
        _preview_header_renderer =
            std::move(other._preview_header_renderer);
        _preview_renderer = std::move(other._preview_renderer);
        _menu_renderer = std::move(other._menu_renderer);
        _terminal_input_renderer =
            std::move(other._terminal_input_renderer);
        _options_renderer = std::move(other._options_renderer);
    }
    return *this;
}

TerminalCanvas::~TerminalCanvas() {
    leave_alternate_screen();
}

void TerminalCanvas::enter_alternate_screen() {
    _terminal_kernel.enter_alternate_screen();
}

void TerminalCanvas::leave_alternate_screen() {
    _terminal_kernel.leave_alternate_screen();
}

TerminalSize TerminalCanvas::get_terminal_size() {
    return kernels::TerminalKernel::get_terminal_size();
}

TerminalInputRenderer&
TerminalCanvas::terminal_input_renderer() noexcept {
    return _terminal_input_renderer;
}

TerminalLayout TerminalCanvas::calculate_layout(
    const RenderState& state
) const noexcept {
    const TerminalSize terminal =
        kernels::TerminalKernel::get_terminal_size();
    const std::size_t current_lines = std::min(
        terminal.rows,
        _line_buffer.capacity()
    );
    if (state.preview_zoom) {
        constexpr std::size_t zoom_header_rows = 1;
        const std::size_t available_preview_rows =
            current_lines > zoom_header_rows
                ? current_lines - zoom_header_rows
                : std::size_t{0};
        const std::size_t preview_rows =
            std::min(
                available_preview_rows,
                _line_buffer.capacity() -
                    zoom_header_rows
            );
        return TerminalLayout{
            .terminal = terminal,
            .options_header_rows = zoom_header_rows,
            .location_header_rows = 0,
            .preview_rows = preview_rows,
            .menu_rows = 0,
            .status_rows = 0
        };
    }
    const std::size_t fixed_options_header_rows =
        state.options_menu_visible
            ? terminal_constants::LOCATION_HEADER_ROWS
            : std::size_t{1};
    constexpr std::size_t fixed_location_header_rows =
        terminal_constants::LOCATION_HEADER_ROWS;
    constexpr std::size_t preview_separator_rows =
        terminal_constants::PREVIEW_SEPARATOR_ROWS;
    const std::size_t terminal_input_rows =
        state.terminal_input_visible
            ? std::size_t{2}
            : std::size_t{0};
    const std::size_t status_rows =
        state.terminal_input_visible ||
        state.options_menu_visible ||
        state.status_message.empty()
        ? std::size_t{0}
        : std::size_t{1};
    const bool preview_enabled =
        state.options.is_enabled(OptionIndex::Preview);
    const std::size_t reserved_fixed_rows =
        fixed_options_header_rows +
        fixed_location_header_rows +
        (preview_enabled ? preview_separator_rows : std::size_t{0});
    const std::size_t layout_fixed_rows =
        reserved_fixed_rows +
        status_rows +
        terminal_input_rows;

    const std::size_t available_content_rows =
        current_lines > layout_fixed_rows
            ? current_lines - layout_fixed_rows
            : 0;
    const std::size_t preview_rows =
        preview_enabled
            ? available_content_rows /
                terminal_constants::PREVIEW_HEIGHT_DIVISOR
            : std::size_t{0};
    const std::size_t menu_rows =
        available_content_rows -
        preview_rows;

    return TerminalLayout{
        .terminal = terminal,
        .options_header_rows = fixed_options_header_rows,
        .location_header_rows = fixed_location_header_rows,
        .preview_rows = preview_rows,
        .menu_rows = menu_rows,
        .status_rows = status_rows,
        .terminal_input_rows = terminal_input_rows
    };
}

void TerminalCanvas::append_status(
    std::string_view status_message
) noexcept {
    if (status_message.empty()) {
        return;
    }

    (void)_line_buffer.append(kernels::TerminalLine{
        .segments = {
            kernels::TerminalTextSegment{
                .text = terminal_constants::INFO_PREFIX,
                .style = kernels::TerminalStyle::Dim,
                .foreground = kernels::TerminalForeground::Default
            },
            kernels::TerminalTextSegment{
                .text = status_message,
                .style = kernels::TerminalStyle::Dim,
                .foreground = kernels::TerminalForeground::Default
            }
        },
        .segment_count = 2,
        .selected = false
    });
}

void TerminalCanvas::render(RenderState& state) {
    const TerminalLayout layout = calculate_layout(state);
    _line_buffer.reset();

    if (state.preview_zoom) {
        (void)_preview_header_renderer.render(
            _line_buffer,
            layout.terminal.cols,
            state.preview_zoom_path
        );
        (void)_preview_renderer.render_zoom(
            _line_buffer,
            std::span<const std::string>(state.preview_lines),
            layout.terminal,
            layout.preview_rows,
            state.preview_scroll
        );
        const std::size_t frame_rows = std::min(
            _line_buffer.size(),
            layout.terminal.rows
        );
        _terminal_kernel.write_frame(
            _line_buffer.lines().first(frame_rows),
            layout.terminal.cols
        );
        return;
    }

    if (state.options_menu_visible) {
        (void)_options_menu_header_renderer.render(
            _line_buffer,
            layout.terminal.cols
        );
    } else {
        (void)_options_header_renderer.render(
            _line_buffer,
            layout.terminal.cols,
            state.options
        );
    }

    if (state.options.is_enabled(OptionIndex::Preview)) {
        (void)_preview_renderer.render(
            _line_buffer,
            std::span<const std::string>(state.preview_lines),
            state.preview_overflow,
            layout.terminal,
            layout.preview_rows
        );
    }

    (void)_location_header_renderer.render(
        _line_buffer,
        state.current_path,
        layout.terminal.cols,
        state.options,
        state.name_column_start,
        state.size_column_start,
        state.loc_column_start,
        state.depth_column_start,
        state.dirs_column_start,
        state.files_column_start
    );

    if (state.options_menu_visible) {
        (void)_options_renderer.render(
            _line_buffer,
            std::span<const OptionItem>(
                state.options_items.data(),
                state.options_item_count
            ),
            state.selected_index,
            layout.menu_rows
        );
    } else if (state.terminal_input_visible) {
        (void)_terminal_input_renderer.render(
            _line_buffer,
            layout.terminal.cols
        );
    } else {
        const MenuRenderResult menu_result =
            _menu_renderer.render(
                _line_buffer,
                std::span<const MenuItem>(state.menu_items),
                state.selected_index,
                layout.menu_rows,
                state.menu_viewport_start_override,
                state.menu_viewport_start,
                layout.terminal.cols,
                state.name_column_start,
                state.size_column_start,
                state.loc_column_start,
                state.depth_column_start,
                state.dirs_column_start,
                state.files_column_start
            );

        state.menu_viewport_start_override = false;
        state.menu_viewport_start = menu_result.viewport.start;
        state.menu_viewport_end = menu_result.viewport.end;
    }

    if (!state.options_menu_visible) {
        append_status(state.status_message);
    }

    const std::size_t frame_rows = std::min(
        _line_buffer.size(),
        layout.terminal.rows
    );
    _terminal_kernel.write_frame(
        _line_buffer.lines().first(frame_rows),
        layout.terminal.cols
    );
}

} // namespace arex
