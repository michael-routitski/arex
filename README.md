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

Use the main-menu `Options ...` item or press `1` through `8` to toggle the eight
header options. In the options menu, use arrow keys and Right/Enter to toggle the
selected option. Left, Backspace, or Escape closes the options menu.

The `8`/`Preview` toggle hides the preview pane. With the pane hidden, the menu
uses the remaining terminal height.

The `2`/`DIR Size` toggle shows each directory's recursive apparent regular-file
size as `[DIR] [<bytes>] name/`. While a size scan is running, directory rows
show `[DIR] [...] name/`. Changing directories does not restart the
launch-root scan. Completed sizes are reused from cache when returning to
previously visited directories.
Ready sizes cascade through `B`, `KB`, `MB`, `GB`, and `TB` using one decimal
place and integer-only arithmetic.

![Directory browsing preview](media/screenshot-1.jpg)
![Directory navigation preview](media/screenshot-2.jpg)

Run core basic commands instantly.

![File actions preview](media/screenshot-3.jpg)

## Subtle nod to my favorite car

The mighty Mazda RX3

https://en.wikipedia.org/wiki/Mazda_Grand_Familia#/media/File:Mazda-Savanna.JPG

## TODO:

Test on Mac and Windows
