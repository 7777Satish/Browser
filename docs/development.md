# Developing Santra

For installation and keyboard shortcuts, see the [user guide](usage.md).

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

```mermaid
flowchart LR
    Input["SDL input loop"] --> Tab["Selected tab"]
    Tab --> Fetch["Loader thread fetches source"]
    Fetch --> DOM["HTML tokenizer and DOM builder"]
    DOM --> CSS["Stylesheet parsing and matching"]
    CSS --> Layout["Block, inline, and flex layout"]
    Layout --> Ready["Tab publishes ready state"]
    Ready --> Draw["SDL renders the frame"]
```

1. The main thread handles input and selects a tab. When a tab needs a page, `startTabLoad` launches its loader thread.
2. `fetchUrlSync` returns the page contents from a local file or libcurl. The HTML tokenizer emits text and tag tokens. The DOM builder consumes those tokens, parses attributes, and collects style elements and stylesheet links.
3. The CSS parser scans the collected stylesheets, merges their rules, and applies them to the DOM. Declaration parsing fills each node’s `Styles`, including defaults, inherited text properties, and inline styles.
4. The layout tree refers back to the DOM. Block, inline, and flex formatting compute box geometry and word positions. The layout tree can include anonymous boxes for inline runs.
5. The loader signals completion. The main thread takes ownership of the result if the tab still uses that loader, paints the layout with SDL, and draws the browser controls around the page. The clipboard action serializes the DOM and collected stylesheets.

The main thread sets the tab to `TAB_LOADING` when it starts a worker. The worker builds its own page and signals completion through an atomic flag. On the next frame, the main thread transfers that page into the tab, sets `TAB_READY`, and can upload SDL textures. When the selected tab changes size, the main thread can run block layout again on the existing layout tree.

## Resource ownership

- **Tab and loader.** The browser owns the tab list, tab chrome, and published pages. Each loader owns a copy of the URL and produces an independent page. On navigation to a different URL or tab close, the main thread detaches that loader and requests cancellation. The main thread collects cancelled loaders as they finish. An old result can never be published to the tab after detachment.
- **DOM and attributes.** The DOM takes token strings from the tokenizer. A tag keeps the owning `contentStorage` pointer even when `content` advances past its tag name. The attribute map owns its keys and values. `attr_href` and `attr_id` borrow values from that map.
- **Stylesheets.** Each `StyleNode` borrows its DOM node and owns its normalized stylesheet buffer. CSS rules own selector names and borrow declaration text from those buffers. Matched declaration lists borrow the same text. The temporary selector lists used during descent are released as traversal returns.
- **Layout and text.** The page tracks layout node allocations independently of the links used for traversal. Line placements borrow their words from the DOM. A reflow releases the previous placements and reuses the words. Each word owns its surface until the renderer uploads a texture, then owns that texture until the page is released.
- **Shutdown.** The browser hides the window and waits for cancelled loaders to finish before shutting down libcurl and SDL. Renderer-owned UI textures are released with the SDL renderer. Temporary page and stylesheet fetch buffers are released once their consumer has finished with them.

## Where to make changes

| Change | Start here |
| --- | --- |
| Keyboard shortcuts or pointer handling | [src/browser/events.c](../src/browser/events.c) |
| Page replacement or loader state | [src/browser/tabs.c](../src/browser/tabs.c) |
| Local file loading or URL resolution | [src/network/network.c](../src/network/network.c) |
| Token boundaries or ignored HTML content | [src/HTML/tokenizer.c](../src/HTML/tokenizer.c) |
| Element names, attributes, or stylesheet attachment | [src/HTML/tag.c](../src/HTML/tag.c) and [src/HTML/parser.c](../src/HTML/parser.c) |
| Selector matching or supported declarations | [src/CSS/selectors.c](../src/CSS/selectors.c) and [src/CSS/declarations.c](../src/CSS/declarations.c) |
| Box sizing, word wrapping, or flex placement | [src/HTML/layout.c](../src/HTML/layout.c), [src/HTML/inline_layout.c](../src/HTML/inline_layout.c), and [src/HTML/flex_layout.c](../src/HTML/flex_layout.c) |
| Page paint or clipping | [src/renderer/layout.c](../src/renderer/layout.c) |
| Clipboard output | [src/HTML/serialize.c](../src/HTML/serialize.c) |

## Verifying a change

Use the [bundled examples](usage.md#open-a-page) for repeatable local checks.

- **HTML or CSS.** Open `file://pages/default0.html` for linked CSS and `file://pages/default1.html` for embedded CSS. Check the affected element on screen and use Ctrl+Shift+C to inspect the parsed HTML and stylesheets.
- **Layout or painting.** Use `default2.html` for nested flex layout and `default5.html` for mixed-size inline text. Resize the window and scroll, then check clipping and word placement.
- **Tabs or networking.** Open multiple tabs, switch between them, and navigate to a new local file. During a slow load, press Enter repeatedly for the current address, then open a local page in the same tab. The local page should appear while the old load is still pending cancellation. Close a different tab during a slow load and verify that the window and remaining tabs stay responsive.
- **Resource ownership.** In the sanitizer build, load several pages, resize the window, close tabs, and exit normally so leak detection can run at shutdown.

### Sanitizer build

Use a separate object directory to keep sanitizer flags out of the regular build.

```sh
make OBJ_DIR=build/sanitize TARGET=build/santra-sanitize \
    CFLAGS='-std=gnu11 -g -O1 -Wall -pthread -fsanitize=address,undefined -fno-omit-frame-pointer' \
    LDFLAGS='-fsanitize=address,undefined'
ASAN_OPTIONS=detect_leaks=1 ./build/santra-sanitize
```

To remove only this build, use `make clean OBJ_DIR=build/sanitize TARGET=build/santra-sanitize`. The default `make clean` removes the entire `build/` tree.
