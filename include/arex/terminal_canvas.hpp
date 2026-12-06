#ifndef AREX_TERMINAL_CANVAS_HPP
#define AREX_TERMINAL_CANVAS_HPP

#include <arex/kernels/terminal_kernel.hpp>
#include <arex/renderers/location_header_renderer.hpp>
#include <arex/renderers/options_header_renderer.hpp>
#include <arex/renderers/options_menu_header_renderer.hpp>
#include <arex/renderers/preview_header_renderer.hpp>
#include <arex/renderers/menu_renderer.hpp>
#include <arex/renderers/options_renderer.hpp>
#include <arex/renderers/preview_renderer.hpp>
#include <arex/renderers/size_viewer_renderer.hpp>
#include <arex/renderers/terminal_input_renderer.hpp>
#include <arex/terminal_line_buffer.hpp>
#include <arex/terminal_constants.hpp>
#include <arex/options_state.hpp>

#include <cstdint>
#include <array>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace arex {

using TerminalLine = kernels::TerminalLine;
using TerminalSize = kernels::TerminalSize;
namespace terminal_constants = arex::terminal_constants;

enum class ItemKind : std::uint8_t {
    File = 0,
    Directory,
    Action
};

enum class DirectorySizeStatus : std::uint8_t {
    None = 0,
    Waiting,
    Ready
};

struct MenuItem {
    std::string name;
    ItemKind kind{ItemKind::File};
    std::uintmax_t file_size{0};
    bool file_size_visible{false};
    std::uint64_t file_loc_count{0};
    bool file_loc_count_visible{false};
    std::uint8_t file_size_percentage{0};
    std::uint8_t file_loc_percentage{0};
    SizeViewerRank file_size_rank{
        SizeViewerRank::Normal
    };
    SizeViewerRank file_loc_rank{
        SizeViewerRank::Normal
    };
    DirectorySizeStatus directory_size_status{
        DirectorySizeStatus::None
    };
    std::uintmax_t directory_size{0};
    DirectorySizeStatus directory_depth_status{
        DirectorySizeStatus::None
    };
    std::uint32_t directory_max_depth{0};
    DirectorySizeStatus directory_count_status{
        DirectorySizeStatus::None
    };
    std::uint32_t directory_subdirectory_count{0};
    std::uint32_t directory_file_count{0};
    DirectorySizeStatus directory_loc_status{
        DirectorySizeStatus::None
    };
    std::uint64_t directory_loc_count{0};
    std::uint8_t directory_size_percentage{0};
    std::uint8_t directory_loc_percentage{0};
    SizeViewerRank directory_size_rank{
        SizeViewerRank::Normal
    };
    SizeViewerRank directory_loc_rank{
        SizeViewerRank::Normal
    };
    std::array<char, terminal_constants::ATTRIBUTE_TEXT_CAPACITY>
        attributes{};
    std::array<char, terminal_constants::TIMESTAMP_TEXT_CAPACITY>
        created_text{};
    std::array<char, terminal_constants::TIMESTAMP_TEXT_CAPACITY>
        modified_text{};
    bool attributes_visible{false};
    bool created_visible{false};
    bool modified_visible{false};
    std::size_t name_width{0};
    std::uint32_t directory_id{0};
    std::string_view action_label{};
    kernels::TerminalForeground action_label_foreground{
        kernels::TerminalForeground::Yellow
    };
    kernels::TerminalForeground action_name_foreground{
        kernels::TerminalForeground::Default
    };
};

struct RenderState {
    OptionsState options;
    std::vector<std::string> preview_lines;
    bool preview_overflow{false};
    bool preview_zoom{false};
    std::size_t preview_scroll{0};
    std::string preview_zoom_path;
    std::vector<MenuItem> menu_items;
    std::size_t selected_index{0};
    std::size_t menu_viewport_start{0};
    std::size_t menu_viewport_end{0};
    bool menu_viewport_start_override{false};
    std::string current_path;
    std::string status_message;
    bool terminal_input_visible{false};
    std::size_t longest_name{0};
    std::size_t name_column_start{
        terminal_constants::PREFIX_MARKER_WIDTH
    };
    std::size_t size_column_start{
        terminal_constants::PREFIX_MARKER_WIDTH +
        terminal_constants::MINIMUM_NAME_WIDTH +
        terminal_constants::NAME_METADATA_GAP +
        terminal_constants::ATTRIBUTE_COLUMN_SPACING +
        terminal_constants::TIMESTAMP_COLUMN_SPACING +
        terminal_constants::TIMESTAMP_COLUMN_SPACING
    };
    std::size_t loc_column_start{
        terminal_constants::PREFIX_MARKER_WIDTH +
        terminal_constants::MINIMUM_NAME_WIDTH +
        terminal_constants::NAME_METADATA_GAP +
        terminal_constants::ATTRIBUTE_COLUMN_SPACING +
        terminal_constants::TIMESTAMP_COLUMN_SPACING +
        terminal_constants::TIMESTAMP_COLUMN_SPACING +
        terminal_constants::VALUE_COLUMN_WIDTH
    };
    std::size_t depth_column_start{
        terminal_constants::PREFIX_MARKER_WIDTH +
        terminal_constants::MINIMUM_NAME_WIDTH +
        terminal_constants::NAME_METADATA_GAP +
        terminal_constants::ATTRIBUTE_COLUMN_SPACING +
        terminal_constants::TIMESTAMP_COLUMN_SPACING +
        terminal_constants::TIMESTAMP_COLUMN_SPACING +
        terminal_constants::VALUE_COLUMN_WIDTH +
        terminal_constants::VALUE_COLUMN_WIDTH
    };
    std::size_t dirs_column_start{
        terminal_constants::PREFIX_MARKER_WIDTH +
        terminal_constants::MINIMUM_NAME_WIDTH +
        terminal_constants::NAME_METADATA_GAP +
        terminal_constants::ATTRIBUTE_COLUMN_SPACING +
        terminal_constants::TIMESTAMP_COLUMN_SPACING +
        terminal_constants::TIMESTAMP_COLUMN_SPACING +
        terminal_constants::VALUE_COLUMN_WIDTH +
        terminal_constants::VALUE_COLUMN_WIDTH +
        terminal_constants::TABLE_COLUMN_WIDTH
    };
    std::size_t files_column_start{
        terminal_constants::PREFIX_MARKER_WIDTH +
        terminal_constants::MINIMUM_NAME_WIDTH +
        terminal_constants::NAME_METADATA_GAP +
        terminal_constants::ATTRIBUTE_COLUMN_SPACING +
        terminal_constants::TIMESTAMP_COLUMN_SPACING +
        terminal_constants::TIMESTAMP_COLUMN_SPACING +
        terminal_constants::VALUE_COLUMN_WIDTH +
        terminal_constants::VALUE_COLUMN_WIDTH +
        terminal_constants::TABLE_COLUMN_WIDTH +
        terminal_constants::TABLE_COLUMN_WIDTH
    };
    bool options_menu_visible{false};
    std::array<
        OptionItem,
        OptionsState::menu_capacity_value
    > options_items{};
    std::size_t options_item_count{
        OptionsState::menu_capacity_value
    };
};

struct TerminalLayout {
    TerminalSize terminal{};
    std::size_t options_header_rows{1};
    std::size_t location_header_rows{1};
    std::size_t preview_rows{0};
    std::size_t menu_rows{0};
    std::size_t status_rows{0};
    std::size_t terminal_input_rows{0};
};

class TerminalCanvas {
public:
    TerminalCanvas();
    ~TerminalCanvas();

    TerminalCanvas(const TerminalCanvas&) = delete;
    TerminalCanvas& operator=(const TerminalCanvas&) = delete;

    TerminalCanvas(TerminalCanvas&&) noexcept;
    TerminalCanvas& operator=(TerminalCanvas&&) noexcept;

    void enter_alternate_screen();
    void leave_alternate_screen();

    /// Queries terminal dimensions through TerminalKernel.
    [[nodiscard]] static TerminalSize get_terminal_size();

    /// Renders state with automatic menu scrolling bounded to current terminal height.
    void render(RenderState& state);
    [[nodiscard]] TerminalInputRenderer& terminal_input_renderer() noexcept;
    [[nodiscard]] TerminalLayout calculate_layout(
        const RenderState& state
    ) const noexcept;

private:
    void append_status(std::string_view status_message) noexcept;

    TerminalLineBuffer _line_buffer;
    kernels::TerminalKernel _terminal_kernel;
    OptionsHeaderRenderer _options_header_renderer;
    OptionsMenuHeaderRenderer _options_menu_header_renderer;
    LocationHeaderRenderer _location_header_renderer;
    PreviewHeaderRenderer _preview_header_renderer;
    PreviewRenderer _preview_renderer;
    MenuRenderer _menu_renderer;
    TerminalInputRenderer _terminal_input_renderer;
    OptionsRenderer _options_renderer;
};

} // namespace arex

#endif // AREX_TERMINAL_CANVAS_HPP