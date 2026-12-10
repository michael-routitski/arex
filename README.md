# arex - file system at your fingertips - literally. 

[AR]ow [EX]lorer: Fast ergonomic inline terminal navigation utility driven with arrow or awsd keys.

Written in C++20 with hardware sympathy to make this tool run crisp and make UX **very satisfying**.

No external 3rd party lib dependencies. Tested on Debian.

## Installing on Linux

Clone the repo and run `./install.sh`.

With no flags, the installer interactively offers:

- `[1]` Local-only install in `~/.local/bin/arex` (default with Enter)
- `[2]` Global install in `/usr/local/bin/arex`

You can select a destination without prompting:

```bash
./install.sh --local
./install.sh --global
```

Remove installations from both local and global locations with:

```bash
./uninstall.sh
```

## Quick Preview

Navigate the dir tree in the terminal with arrow keys, awsd or vim keys

Preview panes span the terminal width, keep a complete border, place the right border in
the last terminal character column, and truncate long lines instead of wrapping them.
Tab characters in preview text expand to eight-column tab stops before rendering and
truncation so file fields cannot push the preview border past the terminal width.
Menu item rows are right-truncated at the terminal width so metadata and names never
wrap into an additional layout row.

Press `\` on a selected file to open zoom preview. Zoom preview replaces the
options header with `Viewing <full file path>` and uses the second row through
the bottom of the terminal for the complete file. Up/Down, PageUp/PageDown,
Home, and End scroll the file; Right/Enter and forward navigation are disabled.
Left, Backspace, or `\` closes zoom preview.
Zoom preview adds a five-character line-number gutter with four right-aligned
number columns and a colon, plus one space before file text.

Use the main-menu `Options ...` item or press `1` through `8` to toggle the eight
header options. In the options menu, use arrow keys and Right/Enter to toggle the
selected option. Left, Backspace, or Escape closes the options menu.
The options menu replaces the normal header with a two-line header containing
` [Options] ` and `Left/Esc to close, Right/Enter to toggle`.

Size, Depth, Count, and LOC Count are disabled at startup so opening a large
directory does not recursively scan its full tree. Enabling any of these options
starts the shared launch-root metadata scan. Size, Depth, and Count traverse
filesystem metadata without reading source-file contents; LOC Count adds the
source-file pass when enabled. Attributes, Created, Modified, and Preview
remain enabled by default.

The `4`/`LOC Count` toggle shows recursive LOC totals for directories and
individual LOC counts for matching source files. It follows the Size column.
Size and LOC values use a 20-character proportional viewer inside 20-character
columns. The viewer brackets a 16-character display with the value,
and uses dark-blue, orange, or dark-red for the proportional prefix. The remainder
uses the default terminal background.
The highest file and directory values are ranked independently, as are their
second-highest values.
When comment ignoring is enabled in Settings, comment-only lines and block
comments are excluded from LOC totals.

The `8`/`Preview` toggle hides the preview pane. With the pane hidden, the menu
uses the remaining terminal height.

The `1`/`Size` toggle shows regular-file sizes after file names without square
brackets. It also shows recursive directory sizes after directory names.
Directory size scans reuse the launch-root cache and do not restart
when changing directories.
Ready sizes cascade through `B`, `KB`, `MB`, `GB`, and `TB` using one decimal
place and integer-only arithmetic.

The `2`/`Depth` toggle adds the maximum subdirectory chain depth.
The `3`/`Count` toggle adds recursive subdirectory and regular-file counts
separately as `DIRS` and `FILES`.
Size, depth, dirs, and files use separate aligned table columns after names.

Size, Depth, and Count share the same recursive launch-root scan
and cached directory metadata. Options can be re-enabled without repeating the
scan.
DEPTH, DIRS, and FILES values stay stable as the menu viewport scrolls.

The `5`/`Attr` toggle shows POSIX-style mode attributes in the fixed
attribute column, for example `drwxrwxr-x` or `-rw-rw-r--`.

The `6`/`Created` and `7`/`Modified` toggles show fixed
`YYYY-MM-DD HH:MM` timestamps in fixed created/updated columns.
Attributes and timestamps use dim default text.
Fixed fields stay left-aligned and use dim default text. Enabled size, depth,
and count data uses dim default text in right-aligned eight-character
columns after the item name.
Directory and file markers are compact `D` and `F` labels. The NAME column
comes first after the selection marker; ATTR, CREATED, and UPDATED follow
NAME. Directory names use medium cyan text when unselected and bold cyan text when
selected. Metadata remains medium/default text when unselected and normal
brightness when selected. Directory names remain bold in both states and have
no trailing `/`.

![Directory browsing preview](media/screenshot-1.jpg)
![Directory navigation preview](media/screenshot-2.jpg)

Run core basic commands instantly.

![File actions preview](media/screenshot-3.jpg)

File action menus include `Open with <editor>` entries for terminal editors
detected during startup.

File and directory action menus include `New file` and `New dir`.
These actions replace the menu area with a two-line terminal input:
the prompt/status line is shown first, and the name is typed on the line below.
Press Enter to create the entry in the current directory. Existing names,
invalid names, and filesystem errors are shown in red on the status line.
The typed-name line shows a real terminal cursor and hides it again after input closes.
File and directory action menus also include `Delete file` and `Delete dir`.
Delete confirmations use a yellow `[y/N]` prompt; press `y` to delete, `n`
or Enter at the default to cancel. Left/Back arrows and Escape return to the
previous action menu.
Home changes the active menu directory back to the launch root without exiting.

Hotkeys:

- `Insert` creates a new file in the active directory.
- `Shift+Insert` creates a new directory in the active directory.
- `Delete` confirms deletion of the selected file or directory.

## Subtle nod to my favorite car

The mighty Mazda RX3

https://en.wikipedia.org/wiki/Mazda_Grand_Familia#/media/File:Mazda-Savanna.JPG

## TODO:

Test on Mac and Windows
