# Using Santra

## Build and launch

The build uses GNU Make, GCC with GNU C11 support, SDL2, SDL2_gfx, SDL2_image, SDL2_ttf, and libcurl. Package names for Debian and Ubuntu are in the [README](../README.md#quick-start). You’ll need a graphical session with an accelerated renderer that SDL can open.

Run from the repository root so the application can find `assets/` and `pages/`.

| Command | What it does |
| --- | --- |
| `make` | Builds the executable at `./main`. |
| `make run` | Builds and starts the browser. |
| `./main` | Starts the existing build. |
| `make clean` | Removes `main` and the `build/` directory. |

## Open a page

Press **Ctrl+E**, type the address, then press **Enter**. Local addresses start with `file://`. For example, `file://pages/default0.html` opens a file relative to the repository root. An absolute Linux path uses three slashes, as in `file:///tmp/santra-example.html`.

These bundled pages cover different parts of the renderer. Open them from the address bar or use **Ctrl+T** to cycle through the examples.

| Page | What to look at |
| --- | --- |
| [default0.html](../pages/default0.html) | Linked stylesheet and class selectors |
| [default1.html](../pages/default1.html) | Embedded stylesheet and a long, scrollable page |
| [default2.html](../pages/default2.html) | Nested flex layouts |
| [default3.html](../pages/default3.html) | Inline styles and horizontal box placement |
| [default4.html](../pages/default4.html) | Embedded styles with a longer page layout |
| [default5.html](../pages/default5.html) | Inline text with different font sizes and colors |

To try your own page, save this as `/tmp/santra-example.html` and open `file:///tmp/santra-example.html`.

```html
<!doctype html>
<html>
<head>
  <title>Santra Example</title>
  <style>
    .card { width: 240px; padding: 16px; background: #f2eee8; }
  </style>
</head>
<body>
  <div class="card">A small local page for Santra.</div>
</body>
</html>
```

Pressing Enter again for the same address while it loads keeps that request in progress. If you submit a different address, Santra keeps the latest destination and starts it once the current load ends and the tab is active. Closing the tab or quitting can still wait for the current load.

## Shortcuts

| Action | Shortcut |
| --- | --- |
| Focus the address bar | Ctrl+E |
| Submit the address | Enter while the address bar is focused |
| Remove the previous word | Ctrl+Backspace while the address bar is focused |
| Leave the address bar | Esc |
| Open or close a tab | Ctrl+T or Ctrl+W |
| Select a tab by position | Ctrl+1 through Ctrl+8 |
| Select the last tab | Ctrl+9 |
| Switch tabs | Ctrl+Tab or Ctrl+Shift+Tab |
| Copy parsed HTML | Ctrl+Shift+C |
| Scroll the page or tab strip | Mouse wheel over the corresponding area |

The clipboard command reconstructs HTML from the parsed document and embeds collected stylesheets. It’s useful for inspecting the parser output. Paste into a text editor to see what the browser parsed.

## Troubleshooting

| Symptom | What to check |
| --- | --- |
| The build fails on an SDL or curl header | Install the development packages listed in the [README](../README.md#quick-start). |
| The program exits before opening a window | Launch it from the repository root in a graphical session that supports SDL’s accelerated renderer. |
| A local page is blank | Check the path after `file://` and try a bundled example to confirm the renderer is working. |
| A website is blank or laid out differently | Try a local sample. Site rendering depends on the HTML and CSS subset implemented by Santra, and the network loader currently strips explicit HTTP(S) schemes before handing addresses to libcurl. |
| The clipboard command reports that no page is ready | Let the active tab finish loading and try the shortcut again. |
