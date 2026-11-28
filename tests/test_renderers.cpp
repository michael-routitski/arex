#include <arex/renderers/location_header_renderer.hpp>
#include <arex/renderers/options_header_renderer.hpp>
#include <arex/renderers/menu_renderer.hpp>
#include <arex/renderers/options_renderer.hpp>
#include <arex/renderers/preview_renderer.hpp>
#include <arex/terminal_canvas.hpp>
#include <arex/terminal_constants.hpp>

#include <array>
#include <cassert>
#include <cstddef>
#include <string>
#include <string_view>

int main() {
    arex::TerminalLineBuffer buffer;

    auto utf8_character_count =
        [](std::string_view text) noexcept {
            std::size_t count = 0;
            for (std::size_t i = 0; i < text.size();) {
                const unsigned char first =
                    static_cast<unsigned char>(text[i]);
                std::size_t size = 1;
                if ((first & 0xF8U) == 0xF0U) {
                    size = 4;
                } else if ((first & 0xF0U) == 0xE0U) {
                    size = 3;
                } else if ((first & 0xE0U) == 0xC0U) {
                    size = 2;
                }
                i += std::min(size, text.size() - i);
                ++count;
            }
            return count;
        };

    arex::OptionsHeaderRenderer options_header;
    assert(options_header.render(buffer, 256) == 1);
    const arex::kernels::TerminalLine options_header_line =
        buffer.lines()[0];
    assert(options_header_line.segment_count == 1);
    assert(options_header_line.background ==
           arex::kernels::TerminalBackground::DarkGrey);
    assert(options_header_line.segments[0].text.find(
               "[1] FILE Size") != std::string_view::npos);
    assert(options_header_line.segments[0].text.find(
               "[8] Preview") != std::string_view::npos);

    buffer.reset();
    arex::LocationHeaderRenderer location_header;
    assert(location_header.render(
               buffer,
               "/tmp/project",
               80
           ) == 1);
    const arex::kernels::TerminalLine location_header_line =
        buffer.lines()[0];
    assert(location_header_line.segment_count == 1);
    assert(location_header_line.background ==
           arex::kernels::TerminalBackground::DarkGrey);
    assert(location_header_line.segments[0].text ==
           "[Current DIR] /tmp/project");

    buffer.reset();
    arex::PreviewRenderer preview;
    const arex::kernels::TerminalSize terminal{
        .rows = 24,
        .cols = 80
    };
    const arex::PreviewLayout layout =
        preview.calculate_layout(terminal, 4);
    assert(layout.pane_width == 80);
    assert(layout.content_height == 6);

    std::array<std::string, 2> preview_lines{
        "first",
        "second"
    };
    assert(preview.render(
        buffer,
        std::span<const std::string>(preview_lines),
        true,
        terminal,
        3
    ) == 5);
    assert(buffer.size() == 5);
    assert(buffer.lines()[0].segment_count == 1);
    assert(buffer.lines()[3].segment_count >= 2);

    buffer.reset();
    const arex::kernels::TerminalSize wide_terminal{
        .rows = 24,
        .cols = arex::terminal_constants::PREVIEW_MAX_WIDTH
    };
    std::array<std::string, 1> wide_preview_lines{"wide"};
    assert(preview.render(
        buffer,
        std::span<const std::string>(wide_preview_lines),
        false,
        wide_terminal,
        1
    ) == 3);
    assert(utf8_character_count(
               buffer.lines()[0].segments[0].text
           ) ==
           arex::terminal_constants::PREVIEW_MAX_WIDTH);
    assert(buffer.lines()[0].segments[0].text.ends_with("┐"));
    assert(utf8_character_count(
               buffer.lines()[2].segments[0].text
           ) ==
           arex::terminal_constants::PREVIEW_MAX_WIDTH);
    assert(buffer.lines()[2].segments[0].text.ends_with("┘"));

    buffer.reset();
    std::array<arex::MenuItem, 3> menu_items{
        arex::MenuItem{
            .name = "notes.txt",
            .kind = arex::ItemKind::File,
            .file_size = 0,
            .action_label = {}
        },
        arex::MenuItem{
            .name = "src",
            .kind = arex::ItemKind::Directory,
            .file_size = 0,
            .action_label = {}
        },
        arex::MenuItem{
            .name = "Copy /tmp/project",
            .kind = arex::ItemKind::Action,
            .file_size = 0,
            .action_label = arex::terminal_constants::ROOT_ACTION_LABEL
        }
    };
    arex::MenuRenderer menu;
    const arex::MenuRenderResult menu_result =
        menu.render(
            buffer,
            std::span<const arex::MenuItem>(menu_items),
            1,
            2,
            false,
            0,
            80
        );
    assert(menu_result.viewport.start == 0);
    assert(menu_result.viewport.end == 2);
    assert(menu_result.rendered_lines == 2);
    assert(buffer.lines()[0].segments[0].text ==
           arex::terminal_constants::UNSELECTED_PREFIX);
    assert(buffer.lines()[1].segments[0].text ==
           arex::terminal_constants::SELECTED_PREFIX);

    buffer.reset();
    arex::OptionsRenderer options;
    std::array<arex::OptionItem, 1> options_items{
        arex::OptionItem{
            .label = "Show hidden",
            .enabled = false
        }
    };
    const arex::OptionRenderResult options_result =
        options.render(
            buffer,
            std::span<const arex::OptionItem>(options_items),
            0,
            1
        );
    assert(options_result.rendered_lines == 0);
    assert(buffer.size() == 0);

    return 0;
}
