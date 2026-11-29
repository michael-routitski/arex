#include <arex/renderers/location_header_renderer.hpp>
#include <arex/renderers/options_header_renderer.hpp>
#include <arex/renderers/menu_renderer.hpp>
#include <arex/renderers/options_renderer.hpp>
#include <arex/renderers/preview_renderer.hpp>
#include <arex/terminal_canvas.hpp>
#include <arex/terminal_constants.hpp>
#include <arex/options_state.hpp>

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
    assert(options_header_line.segments[0].style ==
           arex::kernels::TerminalStyle::Bold);
    assert(options_header_line.segments[0].text.find(
               "[1] FILE Size") != std::string_view::npos);
    assert(options_header_line.segments[0].text.find(
               "[8] Preview") != std::string_view::npos);

    arex::OptionsState mixed_options;
    mixed_options.set(arex::OptionIndex::Preview, false);
    buffer.reset();
    assert(options_header.render(
               buffer,
               256,
               mixed_options
           ) == 1);
    const arex::kernels::TerminalLine mixed_header =
        buffer.lines()[0];
    assert(mixed_header.segment_count == 8);
    assert(mixed_header.segments[0].style ==
           arex::kernels::TerminalStyle::Bold);
    assert(mixed_header.segments[7].style ==
           arex::kernels::TerminalStyle::Dim);

    buffer.reset();
    assert(options_header.render(
               buffer,
               14,
               mixed_options
           ) == 1);
    const arex::kernels::TerminalLine narrow_mixed_header =
        buffer.lines()[0];
    std::size_t narrow_header_width = 0;
    for (std::size_t i = 0;
         i < narrow_mixed_header.segment_count;
         ++i) {
        narrow_header_width +=
            narrow_mixed_header.segments[i].text.size();
    }
    assert(narrow_header_width <= 14);
    assert(narrow_mixed_header.segment_count == 1);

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
    std::array<arex::MenuItem, 3> directory_size_items{
        arex::MenuItem{
            .name = "waiting",
            .kind = arex::ItemKind::Directory,
            .directory_size_status =
                arex::DirectorySizeStatus::Waiting
        },
        arex::MenuItem{
            .name = "ready",
            .kind = arex::ItemKind::Directory,
            .directory_size_status =
                arex::DirectorySizeStatus::Ready,
            .directory_size = 1024
        },
        arex::MenuItem{
            .name = "disabled",
            .kind = arex::ItemKind::Directory,
            .directory_size_status =
                arex::DirectorySizeStatus::None
        }
    };
    (void)menu.render(
        buffer,
        std::span<const arex::MenuItem>(directory_size_items),
        0,
        3,
        false,
        0,
        80
    );
    assert(buffer.lines()[0].segments[1].text ==
           arex::terminal_constants::DIRNAME_LABEL);
    assert(buffer.lines()[0].segments[2].text ==
           arex::terminal_constants::WAITING_DIR_SIZE_LABEL);
    assert(buffer.lines()[0].segments[3].text == "waiting");
    assert(buffer.lines()[0].segments[4].text == "/");
    assert(buffer.lines()[1].segments[2].text == "[");
    assert(buffer.lines()[1].segments[3].text == "   1.0 KB");
    assert(buffer.lines()[1].segments[4].text == "] ");
    assert(buffer.lines()[1].segments[5].text == "ready");
    assert(buffer.lines()[1].segments[6].text == "/");
    assert(buffer.lines()[2].segments[1].text ==
           arex::terminal_constants::DIRNAME_LABEL);
    assert(buffer.lines()[2].segments[2].text == "disabled");
    assert(buffer.lines()[2].segments[3].text == "/");

    buffer.reset();
    std::array<arex::MenuItem, 1> command_action{
        arex::MenuItem{
            .name = "Copy Path `.icewm`",
            .kind = arex::ItemKind::Action
        }
    };
    (void)menu.render(
        buffer,
        std::span<const arex::MenuItem>(command_action),
        0,
        1,
        false,
        0,
        80
    );
    const arex::kernels::TerminalLine command_action_line =
        buffer.lines()[0];
    assert(command_action_line.segments[1].text ==
           arex::terminal_constants::ACTION_LABEL);
    assert(command_action_line.segments[1].foreground ==
           arex::kernels::TerminalForeground::Yellow);
    assert(command_action_line.segments[2].text ==
           "Copy Path `.icewm`");
    assert(command_action_line.segments[2].foreground ==
           arex::kernels::TerminalForeground::Default);

    buffer.reset();
    std::array<arex::MenuItem, 1> directory_actions_entry{
        arex::MenuItem{
            .name = "Dir Actions ...",
            .kind = arex::ItemKind::Action,
            .action_label =
                arex::terminal_constants::ROOT_ACTION_LABEL,
            .action_name_foreground =
                arex::kernels::TerminalForeground::Yellow
        }
    };
    (void)menu.render(
        buffer,
        std::span<const arex::MenuItem>(directory_actions_entry),
        0,
        1,
        false,
        0,
        80
    );
    const arex::kernels::TerminalLine directory_actions_line =
        buffer.lines()[0];
    assert(directory_actions_line.segments[1].text ==
           arex::terminal_constants::ROOT_ACTION_LABEL);
    assert(directory_actions_line.segments[1].foreground ==
           arex::kernels::TerminalForeground::Yellow);
    assert(directory_actions_line.segments[2].text ==
           "Dir Actions ...");
    assert(directory_actions_line.segments[2].foreground ==
           arex::kernels::TerminalForeground::Yellow);

    buffer.reset();
    std::array<arex::MenuItem, 1> options_entry{
        arex::MenuItem{
            .name = "Options ...",
            .kind = arex::ItemKind::Action,
            .action_label =
                arex::terminal_constants::OPTIONS_ACTION_LABEL,
            .action_label_foreground =
                arex::kernels::TerminalForeground::Magenta,
            .action_name_foreground =
                arex::kernels::TerminalForeground::Magenta
        }
    };
    (void)menu.render(
        buffer,
        std::span<const arex::MenuItem>(options_entry),
        0,
        1,
        false,
        0,
        80
    );
    const arex::kernels::TerminalLine options_entry_line =
        buffer.lines()[0];
    assert(options_entry_line.segments[1].text ==
           arex::terminal_constants::OPTIONS_ACTION_LABEL);
    assert(options_entry_line.segments[1].foreground ==
           arex::kernels::TerminalForeground::Magenta);
    assert(options_entry_line.segments[2].foreground ==
           arex::kernels::TerminalForeground::Magenta);

    buffer.reset();
    arex::OptionsRenderer options;
    std::array<arex::OptionItem, 1> options_items{
        arex::OptionItem{
            .key = "[1]",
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
    assert(options_result.rendered_lines == 1);
    assert(buffer.size() == 1);
        assert(buffer.lines()[0].segment_count == 5);
        assert(buffer.lines()[0].segments[1].text == "[1]");
        assert(buffer.lines()[0].segments[1].foreground ==
               arex::kernels::TerminalForeground::Magenta);
        assert(buffer.lines()[0].segments[3].text == "Show hidden");
        assert(buffer.lines()[0].segments[3].foreground ==
               arex::kernels::TerminalForeground::Default);
        assert(buffer.lines()[0].segments[4].text == " OFF");
        assert(buffer.lines()[0].segments[4].foreground ==
               arex::kernels::TerminalForeground::Red);

    buffer.reset();
    std::array<arex::OptionItem, 4> scroll_options_items{
            arex::OptionItem{.key = "[1]", .label = "First", .enabled = true},
            arex::OptionItem{.key = "[2]", .label = "Second", .enabled = true},
            arex::OptionItem{.key = "[3]", .label = "Third", .enabled = false},
            arex::OptionItem{.key = "[4]", .label = "Fourth", .enabled = true}
    };
    const arex::OptionRenderResult scrolled_options_result =
        options.render(
            buffer,
            std::span<const arex::OptionItem>(scroll_options_items),
            3,
            2
        );
    assert(scrolled_options_result.rendered_lines == 2);
        assert(buffer.lines()[0].segments[3].text == "Third");
        assert(buffer.lines()[1].segments[3].text == "Fourth");
        assert(buffer.lines()[1].segments[4].text == " ON");
        assert(buffer.lines()[1].segments[4].foreground ==
               arex::kernels::TerminalForeground::Green);
    assert(!buffer.lines()[0].selected);
    assert(buffer.lines()[1].selected);

    return 0;
}
