# Developing Santra

## Source tree

| Path | Responsibility |
| --- | --- |
| [src/main.c](../src/main.c) | Initializes SDL and libcurl, polls events, and presents frames. |
| [src/browser](../src/browser/) | SDL input handlers, tab list, navigation, and loader lifetime. |
| [src/network](../src/network/) | Reads local files, fetches remote content with libcurl, and resolves linked addresses. |
| [src/HTML](../src/HTML/) | Tokenizes HTML, parses tags and attributes, builds the DOM, computes layout, and serializes the parsed document. |
| [src/CSS](../src/CSS/) | Parses and merges stylesheet rules, matches selectors, and computes declared and inherited styles. |
| [src/renderer](../src/renderer/) | Owns SDL drawing resources and paints the page, tab strip, address bar, suggestions, and settings menu. |
| [src/utils](../src/utils/) | Attribute hash map and shared SDL mouse state. |
| [include](../include/) | All project headers, grouped by subsystem to mirror the C source directories under `src/`. Project includes use paths relative to `include/`. |
| [assets](../assets/), [pages](../pages/), [screenshots](../screenshots/) | Runtime fonts and images, bundled HTML and CSS, and project previews. |
| [userdata](../userdata/) | Reserved storage. Suggestions currently come from the list in `src/renderer/suggestions.c`. |

Make writes the `main` executable at the repository root and mirrors the source tree under `build/` for object and dependency files. The generated dependency files let Make rebuild objects when a header changes.

## From URL to frame

1. The main thread handles input and selects a tab. When a tab needs a page, `startTabLoad` launches its loader thread.
2. `fetchUrlSync` returns the page contents from a local file or libcurl. The HTML tokenizer emits text and tag tokens. The DOM builder consumes those tokens, parses attributes, and collects style elements and stylesheet links.
3. The CSS parser scans the collected stylesheets, merges their rules, and applies them to the DOM. Declaration parsing fills each node’s `Styles`, including defaults, inherited text properties, and inline styles.
4. The layout tree refers back to the DOM. Block, inline, and flex formatting compute box geometry and word positions. The layout tree can include anonymous boxes for inline runs.
5. The loader publishes the tab’s ready state. The main thread paints the layout with SDL, uploads text textures when needed, and draws the browser controls around the page. The clipboard action serializes the DOM and collected stylesheets.

HTTP and HTTPS inputs currently pass through the original scheme-stripping path before libcurl. The parser, selector matching, and layout routines implement the project’s existing subset of web behavior. Use the bundled pages to check changes to the rendering pipeline.

## Resource ownership

- **Tab and loader.** The browser owns the tab list and each tab’s URL, title texture, and page. The worker borrows the tab and URL until it publishes the ready state. During a load, a submission for the active URL keeps that load in progress. A different URL replaces any pending destination and starts when the worker finishes and the tab is rendered. Tab close and shutdown still wait for an outstanding worker before releasing its data.
- **DOM and attributes.** The DOM takes token strings from the tokenizer. A tag keeps the owning `contentStorage` pointer even when `content` advances past its tag name. The attribute map owns its keys and values. `attr_href` and `attr_id` borrow values from that map.
- **Stylesheets.** Each `StyleNode` borrows its DOM node and owns its normalized stylesheet buffer. CSS rules own selector names and borrow declaration text from those buffers. Matched declaration lists borrow the same text. The temporary selector lists used during descent are released as traversal returns.
- **Layout and text.** The page tracks layout node allocations independently of the links used for traversal. Line placements borrow their words from the DOM. A reflow releases the previous placements and reuses the words. Each word owns its surface until the renderer uploads a texture, then owns that texture until the page is released.
- **Shutdown.** The browser closes tabs before shutting down libcurl and SDL. Renderer-owned UI textures are released with the SDL renderer. Temporary page and stylesheet fetch buffers are released once their consumer has finished with them.

## Checking changes

Build with `make` and open enough tabs to cycle through `pages/default0.html` to `pages/default5.html`. Resize the window, scroll the page, switch tabs, and navigate between local files. Use Ctrl+Shift+C to check the reconstructed HTML and stylesheet output.

For a sanitizer build with GCC, use a different object directory so the regular build can still be used.

```sh
make OBJ_DIR=build/sanitize TARGET=build/santra-sanitize \
    CFLAGS='-std=gnu11 -g -O1 -Wall -pthread -fsanitize=address,undefined -fno-omit-frame-pointer' \
    LDFLAGS='-fsanitize=address,undefined'
./build/santra-sanitize
```
