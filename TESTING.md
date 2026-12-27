# Validation — Luvarek Terminal 1.0.4

Linux amd64 test environment: Debian 13, GCC 14.2, Qt 6.8.2, CMake 4.5.2.
A privately extracted Qt SDK was used without global installation.

Checks:
- Complete CMake build against the selected external Qt6 SDK, with the
  statically bundled QTermWidget 2.1.0 engine.
- Debian package creation after compilation and packaging-only recovery,
  ownership-derived runtime dependencies, strict ownership validation and
  local package documentation for unregistered but available runtime libraries.
- No personal username in application, package or project metadata.
- 97 application strings, 130 Qt dialog fallback source strings and 28
  QTermWidget strings, each complete for the 12 supported languages.
  Portuguese and Chinese use the Brazilian Portuguese and Simplified Chinese
  Qt fallback catalogs respectively, with upstream additional regional
  engine catalogs retained.
- Live per-language audit of Copy, About, default profile, search bar text,
  Qt dialog Cancel fallback and translated CLI help.
- PTY smoke test, tabs, nested split panes, closing a pane, keyboard mappings
  and color schemes.
- Long history test with 1,005,000 output lines, both whole-history clipboard
  paths and right-click menu, using a migrated older finite-history profile.
- Actual widget screenshots of terminal panes and the About dialog, generated
  by the reproducible screenshot test. Capture uses a dark demo terminal
  profile in an isolated directory; the production interface continues to
  follow the system theme.

Reproduce after building:

    python3 tests/localization.py ./build/luvarek-terminal
    tests/smoke.sh
    LUVAREK_HISTORY_TEST_LINES=1005000 tests/history.sh
    tests/package-deb.sh
    tests/screenshots.sh

Limits of this validation: the actual Essora Qt 6.11.2 SDK, real X11/XLibre
and Wayland desktop clipboard/compositor, and external native-dialog toolkit
translations must be checked on the target distribution. Tests and screenshots
here run on the Qt offscreen platform. The local test DEB is not distributed
because the test SDK uses its own local runtime search path.
