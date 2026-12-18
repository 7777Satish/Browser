# Contributing to Santra

Start with the [README](README.md#quick-start) for the build and the [developer guide](docs/development.md) for the renderer and tab loader.

## Report a bug

Include the commit you built, your operating system, and the steps to reproduce the issue. Describe what you expected to see and what appeared. For rendering bugs, attach a small HTML/CSS example and a screenshot if the problem is visible. For a crash or build failure, include the terminal output or sanitizer trace.

A local file that reproduces a rendering problem is easier for others to check than a live website. If the document parses but displays incorrectly, include the parsed HTML from **Ctrl+Shift+C** when it helps explain the issue.

## Submit a change

1. Create a branch for the change and build the current version before editing.
2. Put C sources in the relevant directory under `src/` and headers in the matching directory under `include/`.
3. Build the change with `make` and follow the [checks for your subsystem](docs/development.md#verifying-a-change). Run the sanitizer build when your change affects resource ownership or tab loading.
4. Update the documentation when setup, controls, or expected behavior changes.
5. In the pull request, describe the behavior that changed and the checks you ran. Include a screenshot for a visible rendering change and a minimal example for parser or layout fixes when available.
