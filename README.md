# Santra

Santra is an experimental browser written in C with SDL2. It reads HTML, applies a subset of CSS, and draws text and boxes in a desktop window. The bundled pages make it easy to try the renderer and work on the parser or layout engine offline.

![Santra rendering a bundled example page](screenshots/Screenshot%20from%202026-09-06%2018-23-33.png)

[Watch the demo](screenshots/santra.gif)

## Quick start

On Debian or Ubuntu, install the build dependencies.

```sh
sudo apt install build-essential libsdl2-dev libsdl2-gfx-dev libsdl2-image-dev libsdl2-ttf-dev libcurl4-openssl-dev
```

From the repository root, build and launch Santra.

```sh
make run
```

The first tab opens a bundled example. Press **Ctrl+E**, enter `file://pages/default0.html`, and press **Enter** to try a page with a linked stylesheet. Press **Ctrl+Shift+C** to copy the parsed HTML and its collected stylesheets.

## Rendering support

Santra covers a subset of HTML and CSS for static pages. It handles inline and linked stylesheets, tag, class, and ID selectors, text wrapping, block layout, and experimental flex layout. JavaScript execution, CSS Grid, and web page image rendering are outside the current implementation. The bundled pages are the most reliable starting point for exploring what renders today.

## Documentation

- [User guide](docs/usage.md) covers setup, keyboard shortcuts, sample pages, and troubleshooting.
- [Developer guide](docs/development.md) explains the source tree, rendering pipeline, memory ownership, and how to verify a change.
- [Contributing](CONTRIBUTING.md) describes how to report bugs and prepare a pull request.

## License

Santra is available under the [MIT license](LICENSE). The bundled [Poppins](assets/Poppins/OFL.txt) and [Montserrat](assets/Montserrat/OFL.txt) fonts use the SIL Open Font License.
