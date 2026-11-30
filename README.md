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

Preview panes keep a complete border, cap their width by `PREVIEW_MAX_WIDTH`, and truncate
long lines instead of wrapping them.

Use the main-menu `Options ...` item or press `1` through `7` to toggle the seven
header options. In the options menu, use arrow keys and Right/Enter to toggle the
selected option. Left, Backspace, or Escape closes the options menu.

The `7`/`Preview` toggle hides the preview pane. With the pane hidden, the menu
uses the remaining terminal height.

The `1`/`Size` toggle shows regular-file sizes immediately in bracketed fixed
size format before file names. It also shows recursive directory sizes in the
same format. Directory size scans reuse the launch-root cache and do not restart
when changing directories.
Ready sizes cascade through `B`, `KB`, `MB`, `GB`, and `TB` using one decimal
place and integer-only arithmetic.

The `2`/`Depth` toggle adds the maximum subdirectory chain depth as `D:<depth>`.
The `3`/`Count` toggle adds recursive subdirectory and regular-file counts as
`D:<subdirectories> F:<files>`. Size, Depth, and Count appear together after
the item name in one bracketed group.

Size, Depth, and Count share the same recursive launch-root scan
and cached directory metadata. Options can be re-enabled without repeating the
scan.

The `4`/`Attr` toggle shows POSIX-style mode attributes in the fixed
attribute column, for example `drwxrwxr-x` or `-rw-rw-r--`.

The `5`/`Created` and `6`/`Modified` toggles show fixed
`YYYY-MM-DD HH:MM` timestamps in fixed created/updated columns.
Attributes and timestamps use dim text in the file or directory foreground.
Fixed fields stay left-aligned. Enabled size, depth, and count data follows
the item name in one bracketed group, for example
`[   12.2 KB, D:3, D:12 F:48]`.

![Directory browsing preview](media/screenshot-1.jpg)
![Directory navigation preview](media/screenshot-2.jpg)

Run core basic commands instantly.

![File actions preview](media/screenshot-3.jpg)

## Subtle nod to my favorite car

The mighty Mazda RX3

https://en.wikipedia.org/wiki/Mazda_Grand_Familia#/media/File:Mazda-Savanna.JPG

## TODO:

Test on Mac and Windows
