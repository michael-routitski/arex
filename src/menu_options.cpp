#include <arex/menu_options.hpp>

namespace arex {

namespace {

constexpr std::array<
    std::string_view,
    OptionsState::count_value
> option_keys{
    "[1]", "[2]", "[3]", "[4]", "[5]", "[6]", "[7]", "[8]"
};

constexpr std::array<
    std::string_view,
    OptionsState::count_value
> option_labels{
    "Size",
    "Depth",
    "Count",
    "LOC Count",
    "Attr",
    "Created",
    "Modified",
    "Preview"
};

OptionIndex option_index(std::size_t index) noexcept {
    return static_cast<OptionIndex>(index);
}

std::size_t option_index(kernels::KeyCode key) noexcept {
    switch (key) {
        case kernels::KeyCode::One: return 0;
        case kernels::KeyCode::Two: return 1;
        case kernels::KeyCode::Three: return 2;
        case kernels::KeyCode::Four: return 3;
        case kernels::KeyCode::Five: return 4;
        case kernels::KeyCode::Six: return 5;
        case kernels::KeyCode::Seven: return 6;
        case kernels::KeyCode::Eight: return 7;
        default: return OptionsState::count_value;
    }
}

} // namespace

MenuOptions::MenuOptions(
    OptionsState& state,
    std::size_t& navigation_selected_index,
    RenderState& render_state
) noexcept
    : _state(state),
      _navigation_selected_index(navigation_selected_index),
      _render_state(render_state) {}

void MenuOptions::rebuild_render_menu() {
    for (std::size_t i = 0; i < OptionsState::count_value; ++i) {
        _option_items[i] = OptionItem{
            .key = option_keys[i],
            .label = option_labels[i],
            .enabled = _state.is_enabled(option_index(i))
        };
    }
    _render_state.options_items = _option_items;
    _render_state.options_item_count = OptionsState::count_value;
    _render_state.name_column_start =
        _state.name_column_start();
    std::size_t fixed_width = 0;
    if (_state.is_enabled(OptionIndex::Attributes)) {
        fixed_width +=
            terminal_constants::ATTRIBUTE_COLUMN_SPACING;
    }
    if (_state.is_enabled(OptionIndex::Created)) {
        fixed_width +=
            terminal_constants::TIMESTAMP_COLUMN_SPACING;
    }
    if (_state.is_enabled(OptionIndex::Modified)) {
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

void MenuOptions::open() {
    _selected_index = 0;
    _render_state.options_menu_visible = true;
    _render_state.selected_index = 0;
    _render_state.status_message.clear();
    rebuild_render_menu();
}

void MenuOptions::close(bool clear_status) {
    _render_state.options_menu_visible = false;
    _render_state.selected_index =
        _navigation_selected_index;
    if (clear_status) {
        _render_state.status_message.clear();
    }
}

MenuEvent MenuOptions::handle_key(kernels::KeyCode key) {
    switch (key) {
        case kernels::KeyCode::Up:
            if (_selected_index > 0) {
                --_selected_index;
                _render_state.selected_index =
                    _selected_index;
            }
            break;
        case kernels::KeyCode::Down:
            if (_selected_index + 1 <
                OptionsState::count_value) {
                ++_selected_index;
                _render_state.selected_index =
                    _selected_index;
            }
            break;
        case kernels::KeyCode::Enter:
        case kernels::KeyCode::Right:
            _state.toggle(option_index(_selected_index));
            rebuild_render_menu();
            break;
        case kernels::KeyCode::Escape:
        case kernels::KeyCode::Left:
        case kernels::KeyCode::Backspace:
            close();
            return {MenuEventType::CloseOptions, {}};
        default: {
            const std::size_t index = option_index(key);
            if (index < OptionsState::count_value) {
                _state.toggle(index);
                rebuild_render_menu();
            }
            break;
        }
    }
    return MenuEvent{};
}

} // namespace arex
