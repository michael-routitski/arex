#include <arex/renderers/location_header_renderer.hpp>
#include <arex/renderers/options_header_renderer.hpp>
#include <arex/renderers/options_menu_header_renderer.hpp>
#include <arex/renderers/preview_header_renderer.hpp>
#include <arex/renderers/menu_renderer.hpp>
#include <arex/renderers/options_renderer.hpp>
#include <arex/renderers/preview_renderer.hpp>
#include <arex/renderers/terminal_input_renderer.hpp>
#include <arex/renderers/size_viewer_renderer.hpp>
#include <arex/terminal_canvas.hpp>
#include <arex/terminal_constants.hpp>
#include <arex/options_state.hpp>

#include <array>
#include <cassert>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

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
    auto terminal_line_width =
        [&utf8_character_count](
            const arex::kernels::TerminalLine& line
        ) noexcept {
            std::size_t width = 0;
            for (std::size_t i = 0;
                 i < line.segment_count;
                 ++i) {
                const arex::kernels::TerminalTextSegment& segment =
                    line.segments[i];
                width +=
                    utf8_character_count(segment.text) *
                    segment.repeat_count;
            }
            return width;
        };

    arex::OptionsHeaderRenderer options_header;
    assert(options_header.render(buffer, 256) == 1);
    const arex::kernels::TerminalLine options_header_line =
        buffer.lines()[0];
    assert(options_header_line.segment_count == 8);
    assert(options_header_line.background ==
           arex::kernels::TerminalBackground::DarkGrey);
    assert(options_header_line.segments[0].style ==
           arex::kernels::TerminalStyle::Dim);
    assert(options_header_line.segments[0].text ==
           "[1] Size");
    assert(options_header_line.segments[3].text.find(
               "[4] LOC Count") != std::string_view::npos);
    assert(options_header_line.segments[7].style ==
           arex::kernels::TerminalStyle::Bold);
    assert(options_header_line.segments[7].text.find(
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
           arex::kernels::TerminalStyle::Dim);
    assert(mixed_header.segments[4].style ==
           arex::kernels::TerminalStyle::Bold);
    assert(mixed_header.segments[7].style ==
           arex::kernels::TerminalStyle::Dim);

    buffer.reset();
    arex::OptionsMenuHeaderRenderer options_menu_header;
    assert(options_menu_header.render(buffer, 80) == 2);
    assert(buffer.lines()[0].background ==
           arex::kernels::TerminalBackground::DarkGrey);
    assert(buffer.lines()[0].segments[0].text ==
           " [Options] ");
    assert(buffer.lines()[0].segments[0].style ==
           arex::kernels::TerminalStyle::Bold);
    assert(buffer.lines()[1].background ==
           arex::kernels::TerminalBackground::DarkGrey);
    assert(buffer.lines()[1].segments[0].text ==
           "Left/Esc to close, Right/Enter to toggle");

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
    assert(narrow_mixed_header.segment_count <= 7);

    buffer.reset();
    arex::LocationHeaderRenderer location_header;
    assert(location_header.render(
               buffer,
               "/tmp/project",
               80
           ) == 2);
    const arex::kernels::TerminalLine location_header_line =
        buffer.lines()[0];
    assert(location_header_line.segment_count == 1);
    assert(location_header_line.background ==
           arex::kernels::TerminalBackground::DarkGrey);
    assert(location_header_line.segments[0].text ==
           "[Current DIR] /tmp/project");
    const arex::kernels::TerminalLine table_header_line =
        buffer.lines()[1];
    assert(table_header_line.segment_count == 1);
    assert(table_header_line.segments[0].text.find("ATTR") !=
           std::string_view::npos);
    assert(table_header_line.segments[0].text.find("ATTR") ==
           std::size_t{11});
    assert(table_header_line.segments[0].text.find("CREATED") !=
           std::string_view::npos);
    assert(table_header_line.segments[0].text.find("CREATED") ==
           std::size_t{23});
    assert(table_header_line.segments[0].text.find("UPDATED") !=
           std::string_view::npos);
    assert(table_header_line.segments[0].text.find("UPDATED") ==
           std::size_t{41});
    assert(table_header_line.segments[0].text.find("NAME") !=
           std::string_view::npos);
    assert(table_header_line.segments[0].text.find("NAME") ==
           std::size_t{5});

    buffer.reset();
    arex::OptionsState table_options;
    table_options.set(arex::OptionIndex::Size, true);
    table_options.set(arex::OptionIndex::LocCount, true);
    table_options.set(arex::OptionIndex::DirDepth, true);
    table_options.set(arex::OptionIndex::DirCount, true);
    assert(location_header.render(
               buffer,
               "/tmp/project",
               120,
               table_options,
               12
           ) == 2);
    const arex::kernels::TerminalLine metadata_header =
        buffer.lines()[1];
    assert(metadata_header.segment_count == 1);
    const std::string_view metadata_header_text =
        metadata_header.segments[0].text;
    assert(metadata_header_text.find("SIZE") !=
           std::string_view::npos);
    assert(metadata_header_text.find("LOC") !=
           std::string_view::npos);
    assert(metadata_header_text.find("DEPTH") !=
           std::string_view::npos);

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
    assert(buffer.lines()[0].segment_count == 3);
    assert(buffer.lines()[0].segments[
               buffer.lines()[0].segment_count - 1
           ].text == "┐");
    assert(buffer.lines()[3].segment_count >= 2);

    buffer.reset();
    const arex::kernels::TerminalSize wide_terminal{
        .rows = 24,
        .cols = 120
    };
    std::array<std::string, 1> wide_preview_lines{"wide"};
    assert(preview.render(
        buffer,
        std::span<const std::string>(wide_preview_lines),
        false,
        wide_terminal,
        1
    ) == 3);
    assert(terminal_line_width(buffer.lines()[0]) == 120);
    assert(terminal_line_width(buffer.lines()[1]) == 120);
    assert(terminal_line_width(buffer.lines()[2]) == 120);
    assert(buffer.lines()[0].segments[
               buffer.lines()[0].segment_count - 1
           ].text == "┐");
    assert(buffer.lines()[2].segments[
               buffer.lines()[2].segment_count - 1
           ].text == "┘");

    buffer.reset();
    std::array<std::string, 1> short_tab_preview_lines{
        "a\tb"
    };
    assert(preview.render(
               buffer,
               std::span<const std::string>(short_tab_preview_lines),
               false,
               terminal,
               1
           ) == 3);
    assert(terminal_line_width(buffer.lines()[1]) == 80);
    for (std::size_t i = 0;
         i < buffer.lines()[1].segment_count;
         ++i) {
        assert(
            buffer.lines()[1].segments[i].text.find('\t') ==
            std::string_view::npos
        );
    }

    buffer.reset();
    std::array<std::string, 1> tab_preview_lines{
        "1234567\tX"
    };
    const arex::kernels::TerminalSize narrow_terminal{
        .rows = 24,
        .cols = 12
    };
    assert(preview.render(
               buffer,
               std::span<const std::string>(tab_preview_lines),
               false,
               narrow_terminal,
               1
           ) == 3);
    assert(terminal_line_width(buffer.lines()[1]) == 12);
    for (std::size_t i = 0;
         i < buffer.lines()[1].segment_count;
         ++i) {
        assert(
            buffer.lines()[1].segments[i].text.find('\t') ==
            std::string_view::npos
        );
    }
    assert(buffer.lines()[1].segments[
               buffer.lines()[1].segment_count - 1
           ].text == " │");

    buffer.reset();
    arex::PreviewHeaderRenderer preview_header;
    assert(preview_header.render(
               buffer,
               80,
               "/tmp/project/preview.txt"
           ) == 1);
    assert(buffer.lines()[0].background ==
           arex::kernels::TerminalBackground::DarkGrey);
    assert(buffer.lines()[0].segment_count == 2);
    assert(buffer.lines()[0].segments[0].style ==
           arex::kernels::TerminalStyle::Bold);
    assert(buffer.lines()[0].segments[0].text == "Viewing ");
    assert(buffer.lines()[0].segments[1].text ==
           "/tmp/project/preview.txt");

    buffer.reset();
    std::array<std::string, 4> zoom_lines{
        "first",
        "second",
        "third",
        "fourth"
    };
    assert(preview.render_zoom(
               buffer,
               std::span<const std::string>(zoom_lines),
               terminal,
               3,
               1
           ) == 3);
    assert(buffer.size() == 3);
    assert(terminal_line_width(buffer.lines()[0]) == 80);
    assert(terminal_line_width(buffer.lines()[1]) == 80);
    assert(terminal_line_width(buffer.lines()[2]) == 80);
    assert(buffer.lines()[0].segments[0].repeat_count == 3);
    assert(buffer.lines()[0].segments[0].background ==
           arex::kernels::TerminalBackground::DarkGrey);
    assert(buffer.lines()[0].segments[1].text == "2");
    assert(buffer.lines()[0].segments[1].background ==
           arex::kernels::TerminalBackground::DarkGrey);
    assert(buffer.lines()[0].segments[2].text == ":");
    assert(buffer.lines()[0].segments[2].background ==
           arex::kernels::TerminalBackground::DarkGrey);
    assert(buffer.lines()[0].segments[3].text == " ");
    assert(buffer.lines()[0].segments[3].background ==
           arex::kernels::TerminalBackground::Default);
    assert(buffer.lines()[0].segments[4].text == "second");
    assert(buffer.lines()[0].segments[4].style ==
           arex::kernels::TerminalStyle::Dimmer);
    assert(buffer.lines()[1].segments[4].style ==
           arex::kernels::TerminalStyle::Dim);
    assert(buffer.lines()[2].segments[4].style ==
           arex::kernels::TerminalStyle::Normal);

    buffer.reset();
    assert(preview.render_zoom(
               buffer,
               std::span<const std::string>(zoom_lines),
               terminal,
               3,
               0
           ) == 3);
    assert(buffer.lines()[1].segments[4].style ==
           arex::kernels::TerminalStyle::Dim);
    assert(buffer.lines()[2].segments[4].style ==
           arex::kernels::TerminalStyle::Dimmer);

    buffer.reset();
    std::array<std::string, 1> tab_zoom_lines{"A\tB"};
    const arex::kernels::TerminalSize narrow_zoom_terminal{
        .rows = 24,
        .cols = 8
    };
    assert(preview.render_zoom(
               buffer,
               std::span<const std::string>(tab_zoom_lines),
               narrow_zoom_terminal,
               1,
               0
           ) == 1);
    assert(terminal_line_width(buffer.lines()[0]) == 8);
    for (std::size_t i = 0;
         i < buffer.lines()[0].segment_count;
         ++i) {
        assert(
            buffer.lines()[0].segments[i].text.find('\t') ==
            std::string_view::npos
        );
    }

    buffer.reset();
    std::vector<std::string> long_zoom_lines(
        1234,
        "long-file-line"
    );
    assert(preview.render_zoom(
               buffer,
               std::span<const std::string>(long_zoom_lines),
               terminal,
               1,
               1233
           ) == 1);
    assert(terminal_line_width(buffer.lines()[0]) == 80);
    assert(buffer.lines()[0].segments[0].text == "1");
    assert(buffer.lines()[0].segments[1].text == "2");
    assert(buffer.lines()[0].segments[2].text == "3");
    assert(buffer.lines()[0].segments[3].text == "4");
    assert(buffer.lines()[0].segments[4].text == ":");

    buffer.reset();
    assert(preview.render_zoom(
               buffer,
               std::span<const std::string>(zoom_lines),
               terminal,
               6,
               0
           ) == 6);
    assert(buffer.size() == 6);
    assert(buffer.lines()[4].segment_count == 1);
    assert(buffer.lines()[4].segments[0].repeat_count == 80);
    assert(buffer.lines()[4].segments[0].text == " ");
    assert(terminal_line_width(buffer.lines()[4]) == 80);
    assert(buffer.lines()[5].segment_count == 1);
    assert(buffer.lines()[5].segments[0].repeat_count == 80);
    assert(buffer.lines()[5].segments[0].text == " ");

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
            .directory_size_status =
                arex::DirectorySizeStatus::Ready,
            .directory_size = 1024,
            .directory_depth_status =
                arex::DirectorySizeStatus::Ready,
            .directory_max_depth = 2,
            .directory_count_status =
                arex::DirectorySizeStatus::Ready,
            .directory_subdirectory_count = 12,
            .directory_file_count = 48,
            .directory_loc_status =
                arex::DirectorySizeStatus::Ready,
            .directory_loc_count = 1234,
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
            120,
            12
        );
    assert(menu_result.viewport.start == 0);
    assert(menu_result.viewport.end == 2);
    assert(menu_result.rendered_lines == 2);
    assert(buffer.lines()[0].segments[0].text ==
           arex::terminal_constants::UNSELECTED_PREFIX);
    assert(buffer.lines()[1].segments[0].text ==
           arex::terminal_constants::SELECTED_PREFIX);
    std::string directory_menu_text;
    for (const arex::kernels::TerminalTextSegment& segment :
         buffer.lines()[1].segments) {
        if (segment.text.empty()) {
            break;
        }
        directory_menu_text.append(segment.text);
    }
    bool saw_dim_file_variable_metadata = false;
    bool saw_depth_column = false;
    bool saw_dirs_column = false;
    bool saw_files_column = false;
    bool saw_bold_directory_name = false;
    bool saw_directory_marker = false;
    bool saw_file_marker = false;
    bool saw_loc_column = false;
    for (const arex::kernels::TerminalTextSegment& segment :
         buffer.lines()[1].segments) {
        if (segment.text.find("D ") != std::string::npos) {
            saw_directory_marker = true;
        }
        if (segment.text.find("src") != std::string::npos) {
            assert(segment.style ==
                   arex::kernels::TerminalStyle::Bold);
            assert(segment.foreground ==
                   arex::kernels::TerminalForeground::Cyan);
            saw_bold_directory_name = true;
        }
        if (segment.text.find("1.0 KB") != std::string::npos) {
            assert(segment.style ==
                   arex::kernels::TerminalStyle::Full);
            assert(segment.foreground ==
                   arex::kernels::TerminalForeground::Default);
            assert(segment.text.find("[") == std::string::npos);
            assert(segment.text.find("]") == std::string::npos);
            saw_dim_file_variable_metadata = true;
        }
        if (segment.text.find("       2") != std::string::npos) {
            saw_depth_column = true;
        }
        if (segment.text.find("      12") != std::string::npos) {
            saw_dirs_column = true;
        }
        if (segment.text.find("      48") != std::string::npos) {
            saw_files_column = true;
        }
        if (segment.text.find("1234") != std::string::npos) {
            assert(segment.style ==
                   arex::kernels::TerminalStyle::Full);
            saw_loc_column = true;
        }
    }
    assert(saw_dim_file_variable_metadata);
    assert(saw_depth_column);
    assert(saw_dirs_column);
    assert(saw_files_column);
    assert(saw_loc_column);
    assert(saw_bold_directory_name);
    assert(saw_directory_marker);
    for (const arex::kernels::TerminalTextSegment& segment :
         buffer.lines()[0].segments) {
        if (segment.text.find("F ") != std::string::npos) {
            saw_file_marker = true;
        }
    }
    assert(saw_file_marker);

    buffer.reset();
    std::array<arex::MenuItem, 1> long_menu_items{
        arex::MenuItem{
            .name = "very-long-directory-name-that-must-not-wrap/"
                    "abcdefghijklmnopqrstuvwxyz",
            .kind = arex::ItemKind::Directory,
            .directory_size_status =
                arex::DirectorySizeStatus::Ready,
            .directory_size = 1024,
            .directory_depth_status =
                arex::DirectorySizeStatus::Ready,
            .directory_max_depth = 12,
            .directory_count_status =
                arex::DirectorySizeStatus::Ready,
            .directory_subdirectory_count = 30,
            .directory_file_count = 300,
            .attributes = {
                'd','r','w','x','r','w','x','r','-','x'
            },
            .attributes_visible = true
        }
    };
    arex::MenuRenderer long_menu;
    const arex::MenuRenderResult long_menu_result =
        long_menu.render(
            buffer,
            std::span<const arex::MenuItem>(long_menu_items),
            0,
            1,
            false,
            0,
            40
        );
    assert(long_menu_result.rendered_lines == 1);
    assert(terminal_line_width(buffer.lines()[0]) <= 40);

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
    std::string waiting_row;
    for (const arex::kernels::TerminalTextSegment& segment :
         buffer.lines()[0].segments) {
        if (segment.text.empty()) {
            break;
        }
        waiting_row.append(segment.text);
    }
    assert(waiting_row.find("waiting") != std::string::npos);
    assert(waiting_row.find("waiting/") == std::string::npos);
    assert(waiting_row.find("waiting") != std::string::npos);
    assert(waiting_row.find("...") != std::string::npos);

    std::string ready_row;
    for (const arex::kernels::TerminalTextSegment& segment :
         buffer.lines()[1].segments) {
        if (segment.text.empty()) {
            break;
        }
        ready_row.append(segment.text);
    }
    assert(ready_row.find("ready") != std::string::npos);
    assert(ready_row.find("ready/") == std::string::npos);
    assert(ready_row.find("ready") != std::string::npos);
    assert(ready_row.find("1.0 KB") != std::string::npos);
    std::string disabled_row;
    for (const arex::kernels::TerminalTextSegment& segment :
         buffer.lines()[2].segments) {
        if (segment.text.empty()) {
            break;
        }
        disabled_row.append(segment.text);
    }
    assert(disabled_row.find("disabled") != std::string::npos);
    assert(disabled_row.find("disabled/") == std::string::npos);
    assert(disabled_row.find("disabled") != std::string::npos);

    buffer.reset();
    std::array<arex::MenuItem, 20> scrolling_metadata_items{};
    for (std::size_t i = 0;
         i < scrolling_metadata_items.size();
         ++i) {
        scrolling_metadata_items[i].name =
            "folder-" + std::to_string(i);
        scrolling_metadata_items[i].kind =
            arex::ItemKind::Directory;
        scrolling_metadata_items[i].directory_size_status =
            arex::DirectorySizeStatus::Ready;
        scrolling_metadata_items[i].directory_size =
            1024 + i;
        scrolling_metadata_items[i].directory_depth_status =
            arex::DirectorySizeStatus::Ready;
        scrolling_metadata_items[i].directory_max_depth =
            static_cast<std::uint32_t>(i);
        scrolling_metadata_items[i].directory_count_status =
            arex::DirectorySizeStatus::Ready;
        scrolling_metadata_items[i].directory_subdirectory_count =
            static_cast<std::uint32_t>(i + 100);
        scrolling_metadata_items[i].directory_file_count =
            static_cast<std::uint32_t>(i + 200);
    }
    (void)menu.render(
        buffer,
        std::span<const arex::MenuItem>(scrolling_metadata_items),
        0,
        20,
        false,
        0,
        120,
        10,
        30,
        38,
        46,
        54
    );
    for (std::size_t i = 0;
         i < scrolling_metadata_items.size();
         ++i) {
        auto padded_value =
            [](std::size_t value) {
                const std::string text =
                    std::to_string(value);
                std::string padded(8, ' ');
                padded.replace(
                    8 - text.size(),
                    text.size(),
                    text
                );
                return padded;
            };
        const std::string depth_value =
            padded_value(i);
        const std::string dirs_value =
            padded_value(i + 100);
        const std::string files_value =
            padded_value(i + 200);

        bool saw_depth = false;
        bool saw_dirs = false;
        bool saw_files = false;
        bool saw_name_style = false;
        for (const arex::kernels::TerminalTextSegment& segment :
             buffer.lines()[i].segments) {
            if (segment.text.find(
                    scrolling_metadata_items[i].name
                ) != std::string::npos) {
                assert(segment.style ==
                       (i == 0
                            ? arex::kernels::TerminalStyle::Bold
                            : arex::kernels::TerminalStyle::MediumBold));
                assert(segment.foreground ==
                       arex::kernels::TerminalForeground::Cyan);
                saw_name_style = true;
            }
            if (segment.text.find(depth_value) !=
                std::string::npos) {
                assert(segment.style ==
                       (i == 0
                            ? arex::kernels::TerminalStyle::Full
                            : arex::kernels::TerminalStyle::Medium));
                saw_depth = true;
            }
            if (segment.text.find(dirs_value) !=
                std::string::npos) {
                saw_dirs = true;
            }
            if (segment.text.find(files_value) !=
                std::string::npos) {
                saw_files = true;
            }
        }
        assert(saw_depth);
        assert(saw_dirs);
        assert(saw_files);
        assert(saw_name_style);
    }

    buffer.reset();
    std::array<arex::MenuItem, 2> immediate_metadata_items{
        arex::MenuItem{
            .name = "document.txt",
            .kind = arex::ItemKind::File
        },
        arex::MenuItem{
            .name = "folder",
            .kind = arex::ItemKind::Directory
        }
    };
    immediate_metadata_items[0].attributes = {
        '-', 'r', 'w', '-', 'r', '-', '-', 'r', '-', '-', '\0'
    };
    immediate_metadata_items[0].file_size = 1024;
    immediate_metadata_items[0].file_size_visible = true;
    immediate_metadata_items[0].attributes_visible = true;
    immediate_metadata_items[0].created_visible = true;
    immediate_metadata_items[0].modified_visible = true;
    immediate_metadata_items[0].created_text = {
        '2', '0', '2', '6', '-', '1', '1', '-', '3', '0', ' ',
        '1', '5', ':', '0', '0', '\0'
    };
    immediate_metadata_items[0].modified_text = {
        '2', '0', '2', '6', '-', '1', '1', '-', '3', '0', ' ',
        '1', '5', ':', '1', '0', '\0'
    };
    immediate_metadata_items[1].attributes = {
        'd', 'r', 'w', 'x', 'r', '-', 'x', 'r', '-', 'x', '\0'
    };
    immediate_metadata_items[1].created_text = {
        '2', '0', '2', '6', '-', '1', '1', '-', '2', '9', ' ',
        '0', '9', ':', '0', '0', '\0'
    };
    immediate_metadata_items[1].modified_text = {
        '2', '0', '2', '6', '-', '1', '1', '-', '2', '9', ' ',
        '0', '9', ':', '1', '0', '\0'
    };
    immediate_metadata_items[1].attributes_visible = true;
    immediate_metadata_items[1].created_visible = true;
    immediate_metadata_items[1].modified_visible = true;
    (void)menu.render(
        buffer,
        std::span<const arex::MenuItem>(
            immediate_metadata_items
        ),
        0,
        2,
        false,
        0,
        120
    );
    std::string first_row;
    for (const arex::kernels::TerminalTextSegment& segment :
         buffer.lines()[0].segments) {
        if (segment.text.empty()) {
            break;
        }
        first_row.append(segment.text);
    }
    assert(first_row.find("-rw-r--r--") != std::string::npos);
    assert(first_row.find("2026-11-30 15:00") !=
           std::string::npos);
    assert(first_row.find("2026-11-30 15:10") !=
           std::string::npos);
    assert(first_row.find("document.txt") !=
           std::string::npos);
    assert(first_row.find("document.txt") <
           first_row.find("-rw-r--r--"));
    assert(terminal_line_width(buffer.lines()[0]) <= 120);

    bool saw_full_attributes = false;
    bool saw_full_created = false;
    bool saw_full_modified = false;
    bool saw_full_variable_metadata = false;
    bool saw_bold_file_name = false;
    for (const arex::kernels::TerminalTextSegment& segment :
         buffer.lines()[0].segments) {
        if (segment.text.find("document.txt") !=
            std::string::npos) {
            assert(segment.style ==
                   arex::kernels::TerminalStyle::Bold);
            saw_bold_file_name = true;
        }
        if (segment.text.find("-rw-r--r--") != std::string::npos ||
            segment.text.find("2026-11-30 15:00") !=
                std::string::npos ||
            segment.text.find("2026-11-30 15:10") !=
                std::string::npos ||
            segment.text.find("1.0 KB") != std::string::npos) {
            assert(segment.style ==
                   arex::kernels::TerminalStyle::Full);
            assert(segment.foreground ==
                   arex::kernels::TerminalForeground::Default);
        }
        if (segment.text.find("-rw-r--r--") !=
            std::string::npos) {
            saw_full_attributes = true;
        }
        if (segment.text.find("2026-11-30 15:00") !=
            std::string::npos) {
            saw_full_created = true;
        }
        if (segment.text.find("2026-11-30 15:10") !=
            std::string::npos) {
            saw_full_modified = true;
        }
        if (segment.text.find("1.0 KB") !=
            std::string::npos) {
            assert(segment.text.find("[") == std::string::npos);
            assert(segment.text.find("]") == std::string::npos);
            saw_full_variable_metadata = true;
        }
    }
    assert(saw_full_attributes);
    assert(saw_full_created);
    assert(saw_full_modified);
    assert(saw_full_variable_metadata);
    assert(saw_bold_file_name);

    bool saw_medium_directory_attributes = false;
    bool saw_medium_directory_created = false;
    bool saw_medium_directory_modified = false;
    for (const arex::kernels::TerminalTextSegment& segment :
         buffer.lines()[1].segments) {
        if (segment.text.find("drwxr-xr-x") !=
            std::string::npos) {
            assert(segment.style ==
                   arex::kernels::TerminalStyle::Medium);
            saw_medium_directory_attributes = true;
        }
        if (segment.text.find("2026-11-29 09:00") !=
            std::string::npos) {
            assert(segment.style ==
                   arex::kernels::TerminalStyle::Medium);
            saw_medium_directory_created = true;
        }
        if (segment.text.find("2026-11-29 09:10") !=
            std::string::npos) {
            assert(segment.style ==
                   arex::kernels::TerminalStyle::Medium);
            saw_medium_directory_modified = true;
        }
    }
    assert(saw_medium_directory_attributes);
    assert(saw_medium_directory_created);
    assert(saw_medium_directory_modified);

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

    buffer.reset();
    arex::TerminalInputRenderer terminal_input;
    bool submitted = false;
    terminal_input.get_input(
        "New file name:",
        [&submitted](std::string_view name) {
            submitted = name == "created.txt";
            return submitted;
        }
    );
    for (const char character : std::string("created.txt")) {
        terminal_input.append_character(character);
    }
    assert(terminal_input.render(buffer, 80) == 2);
    assert(buffer.size() == 2);
    assert(buffer.lines()[0].segments[0].text ==
           "New file name:");
    assert(buffer.lines()[1].segments[0].text ==
           "created.txt");
    assert(buffer.lines()[1].cursor);
    assert(buffer.lines()[1].cursor_column == 11);
    assert(terminal_input.prompt_foreground() ==
           arex::kernels::TerminalForeground::Default);

    buffer.reset();
    arex::TerminalInputRenderer delete_input;
    delete_input.get_input(
        "Delete created.txt [y/N]? ",
        [](std::string_view) {
            return true;
        },
        arex::kernels::TerminalForeground::Yellow
    );
    assert(delete_input.render(buffer, 80) == 2);
    assert(buffer.lines()[0].segments[0].text ==
           "Delete created.txt [y/N]? ");
    assert(buffer.lines()[0].segments[0].style ==
           arex::kernels::TerminalStyle::Bold);
    assert(buffer.lines()[0].segments[0].foreground ==
           arex::kernels::TerminalForeground::Yellow);

    terminal_input.show_error("File already exists");
    buffer.reset();
    assert(terminal_input.render(buffer, 80) == 2);
    assert(buffer.lines()[0].segments[0].text ==
           "File already exists");
    assert(buffer.lines()[0].segments[0].style ==
           arex::kernels::TerminalStyle::Bold);
    assert(buffer.lines()[0].segments[0].foreground ==
           arex::kernels::TerminalForeground::Red);

    (void)terminal_input.handle_key(
        arex::kernels::KeyCode::Backspace
    );
    assert(terminal_input.input_text() == "created.tx");
    assert(terminal_input.handle_key(
               arex::kernels::KeyCode::Enter
           ) == arex::TerminalInputEvent::Handled);
    assert(!submitted);
    assert(terminal_input.is_active());
    assert(terminal_input.handle_key(
               arex::kernels::KeyCode::Escape
           ) == arex::TerminalInputEvent::Cancelled);
    assert(!terminal_input.is_active());

    arex::kernels::TerminalLine size_viewer_line;
    arex::SizeViewerRenderer size_viewer;
    size_viewer.render(
        size_viewer_line,
        123,
        50,
        arex::SizeViewerRank::Second,
        arex::SizeViewerMetric::Loc,
        false,
        arex::kernels::TerminalStyle::Medium
    );
    assert(size_viewer_line.segment_count == 4);
    assert(size_viewer_line.segments[0].text == " [");
    assert(size_viewer_line.segments[1].text.size() == 8);
    assert(size_viewer_line.segments[1].background ==
           arex::kernels::TerminalBackground::Orange);
    assert(size_viewer_line.segments[2].text.size() == 8);
    assert(size_viewer_line.segments[2].background ==
           arex::kernels::TerminalBackground::Default);
    assert(size_viewer_line.segments[3].text == "] ");

    std::string size_viewer_text;
    for (std::size_t i = 0;
         i < size_viewer_line.segment_count;
         ++i) {
        size_viewer_text.append(
            size_viewer_line.segments[i].text
        );
    }
    assert(size_viewer_text.find("123") !=
           std::string::npos);

    return 0;
}
