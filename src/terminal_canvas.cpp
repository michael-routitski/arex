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
      _location_header_renderer(
          std::move(other._location_header_renderer)
      ),
      _preview_renderer(std::move(other._preview_renderer)),
      _menu_renderer(std::move(other._menu_renderer)),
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
        _location_header_renderer =
            std::move(other._location_header_renderer);
        _preview_renderer = std::move(other._preview_renderer);
        _menu_renderer = std::move(other._menu_renderer);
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

TerminalLayout TerminalCanvas::calculate_layout(
    const RenderState& state
) const noexcept {
    const TerminalSize terminal =
        kernels::TerminalKernel::get_terminal_size();
    const std::size_t current_lines = std::min(
        terminal.rows,
        _line_buffer.capacity()
    );
    constexpr std::size_t fixed_options_header_rows = 1;
    constexpr std::size_t fixed_location_header_rows = 2;
    constexpr std::size_t preview_separator_rows = 2;
    const std::size_t status_rows = state.status_message.empty()
        ? std::size_t{0}
        : std::size_t{1};
    const bool preview_enabled =
        state.options.is_enabled(OptionIndex::Preview);
    const std::size_t reserved_fixed_rows =
        fixed_options_header_rows +
        fixed_location_header_rows +
        (preview_enabled ? preview_separator_rows : std::size_t{0});
    const std::size_t layout_fixed_rows =
        reserved_fixed_rows + status_rows;

    const std::size_t available_content_rows =
        current_lines > layout_fixed_rows
            ? current_lines - layout_fixed_rows
            : 0;
    const std::size_t preview_rows =
        preview_enabled
            ? available_content_rows / 3
            : std::size_t{0};
    const std::size_t menu_rows =
        available_content_rows - preview_rows;

    return TerminalLayout{
        .terminal = terminal,
        .options_header_rows = fixed_options_header_rows,
        .location_header_rows = fixed_location_header_rows,
        .preview_rows = preview_rows,
        .menu_rows = menu_rows,
        .status_rows = status_rows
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

    (void)_options_header_renderer.render(
        _line_buffer,
        layout.terminal.cols,
        state.options
    );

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
        state.options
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
    } else {
        const MenuRenderResult menu_result =
            _menu_renderer.render(
                _line_buffer,
                std::span<const MenuItem>(state.menu_items),
                state.selected_index,
                layout.menu_rows,
                state.menu_viewport_start_override,
                state.menu_viewport_start,
                layout.terminal.cols
            );

        state.menu_viewport_start_override = false;
        state.menu_viewport_start = menu_result.viewport.start;
        state.menu_viewport_end = menu_result.viewport.end;
    }

    append_status(state.status_message);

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
