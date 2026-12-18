# Santra

Santra is a small browser written in C and SDL2. It loads local files and web pages, builds a document tree, applies a subset of CSS, and paints the resulting layout. It includes tabs, scrolling, and an address bar with bundled suggestions.

![Santra window](screenshots/Screenshot%20from%202026-09-06%2018-23-33.png)
![Santra demo](screenshots/santra.gif)

## Build and run

Install GCC, GNU Make, and the development packages for SDL2, SDL2_gfx, SDL2_image, SDL2_ttf, and libcurl. On Debian-based systems, the package names are listed in the command below.

```sh
sudo apt install build-essential libsdl2-dev libsdl2-gfx-dev libsdl2-image-dev libsdl2-ttf-dev libcurl4-openssl-dev
```

Run these commands from the repository root so Santra can find its fonts, icons, and bundled pages.

```sh
make
./main
```

Use `make clean` to remove the executable and intermediate build files.

## Controls

| Action | Control |
| --- | --- |
| Focus the address bar | Ctrl+E |
| Load the address | Enter while the address bar is focused |
| Leave the address bar | Esc |
| Open or close a tab | Ctrl+T or Ctrl+W |
| Select a tab by position | Ctrl+1 through Ctrl+8, or Ctrl+9 for the last tab |
| Cycle through tabs | Ctrl+Tab or Ctrl+Shift+Tab |
| Copy reconstructed HTML and collected stylesheets | Ctrl+Shift+C |
| Scroll the tab strip or page | Mouse wheel over the corresponding area |

For a local page, enter an address such as `file://pages/default0.html`. New tabs cycle through the six examples in [pages](pages/).

Santra implements a limited set of HTML and CSS, including basic text, box layout, and experimental flex layout. Script content is skipped. The [developer guide](docs/development.md) covers the source tree, page loading, and resource ownership.

Santra is distributed under the [MIT license](LICENSE). The bundled fonts have their own license files under [assets](assets/).
