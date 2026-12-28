# Validation — Luvarek Terminal 1.0.6

Linux amd64 test environment: Debian 13, GCC 14.2, Qt 6.8.2, CMake 3.31.6.
A privately extracted Qt SDK was used without global installation.

Checks:
- Actual PTY SIXEL, direct PNG Kitty and compressed RGB Kitty images;
  fragmented transmission, cursor-size/device queries, rejection of file
  transfer, normal text after malformed control strings, scrolling back to
  image cells and preservation of text history.
- Optional Fastfetch 2.40.4 integration: explicit sixel and kitty image
  types with image encoder enabled, actual colored pixels and successful
  command exit. Auto mode does not detect Luvarek in that version.
- Bash prompt styles, original user startup, PROMPT_COMMAND hooks, interactive
  command execution and unchanged .bashrc. All 12 prompt translations.
- Complete CMake build against the selected external Qt6 SDK, with the
  statically bundled QTermWidget 2.1.0 engine.
- Debian package creation after compilation and packaging-only recovery,
  ownership-derived runtime dependencies, strict ownership validation and
  local package documentation for unregistered but available runtime libraries.
- No personal username in application, package or project metadata.
- 129 application strings, 130 Qt dialog fallback source strings and 28
  QTermWidget strings, each complete for the 12 supported languages.
  Portuguese and Chinese use the Brazilian Portuguese and Simplified Chinese
  Qt fallback catalogs respectively, with upstream additional regional
  engine catalogs retained.
- Live per-language audit of Copy, About, default profile, search bar text,
  Qt dialog Cancel fallback, welcome preferences tab, localized OS Age labels in Preferences and welcome output,
  and translated CLI help.
- PTY smoke test, tabs, nested split panes, closing a pane, keyboard mappings
  and color schemes.
- Long history test with 1,005,000 output lines, both whole-history clipboard
  paths and right-click menu, using a migrated older finite-history profile.
- Welcome test: real custom PNG pixels in terminal panes, image scroll-out and scroll-back,
  information text selection and history, disabled welcome, text-only and image-only modes.
- Live welcome regression: save a new image and size, change visible fields,
  disable and restore the welcome, reject oversized or scrolled-out replacement,
  retain the same shell process and preserve existing command output/history.
  The real fallback dialog opens a new tab with the current welcome while
  the original PTY and history stay intact.
- Native theme regression: 63 Qt palette entries, style and font in the
  normal offscreen launch. Linux user-namespace root handoff reproduces all
  63 supplied colors and the font, rejects an invalid style path and a malformed
  palette, and accepts the ROX-Filer2-QT legacy 60-color representation.
- Actual widget screenshots of terminal panes, the About dialog and Welcome preferences, generated
  by the reproducible screenshot test. Capture uses a dark demo terminal
  profile in an isolated directory; the production interface continues to
  follow the system theme.

Reproduce after building:

    python3 tests/localization.py ./build/luvarek-terminal
    python3 tests/welcome.py ./build/luvarek-terminal
    python3 tests/theme.py ./build/luvarek-terminal
    python3 tests/graphics.py ./build/luvarek-terminal
    python3 tests/prompt.py ./build/luvarek-terminal
    python3 tests/fastfetch.py ./build/luvarek-terminal
    tests/smoke.sh
    LUVAREK_HISTORY_TEST_LINES=1005000 tests/history.sh
    tests/package-deb.sh
    tests/screenshots.sh
    python3 tests/showcase.py ./build/luvarek-terminal

Limits of this validation: the actual Essora Qt 6.11.2 SDK, real X11/XLibre
and Wayland desktop clipboard/compositor, and external native-dialog toolkit
translations must be checked on the target distribution. The root handoff test
uses a Linux user namespace; launching via a real sudo/pkexec/gksu with two
different user IDs and capturing a real graphical session's theme must also be
verified on the target distribution. Tests and screenshots
here run on the Qt offscreen platform. The local test DEB is not distributed
because the test SDK uses its own local runtime search path.
