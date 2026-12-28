# Changelog

## 1.0.6 — Inline graphics and optional modern prompt

- Added SIXEL graphics and a bounded direct-data Kitty graphics subset, including PNG, RGB/RGBA, chunks and zlib compression.
- Added capability and pixel-size responses, cell-based image placement, history scrolling and safe rejection of terminal-requested local file transfers.
- Added optional classic and Powerline-style Bash prompts using the native Qt palette, drawn home icon and separators, user, host and Git branch; preserve user startup files and hooks.
- Added all 12 translations, graphics and prompt regressions, and actual Fastfetch integration tests.

## 1.0.5 — Customizable welcome and native theme integration

- Added native startup image and system information for new interactive tabs and split panes.
- Added welcome settings: complete on/off switch, independent image toggle, personal image, size, field selection and restore defaults.
- Apply welcome changes immediately on Save while the original welcome region remains intact, including new images, sizes, visible fields and updated system values.
- Preserve running shells, tabs, split panes, command output and unlimited history. If the new welcome does not fit or the original region is no longer intact, offer a new tab without closing the old session.
- Image cells scroll with terminal history and are replaced by normal terminal output; welcome text remains copyable.
- Preserve the desktop user’s Qt palette, font and available system-installed style and icon theme when the application is launched with administrative privileges, using an unprivileged theme snapshot without forcing Fusion or loading private user plugins as root.
- Added translations in all 12 supported languages and welcome regression tests, including concise OS Age labels without estimation suffixes.
- Updated screenshots and preserved unlimited scrollback, Qt6 portability and automatic DEB creation.

## 1.0.4 — Initial public release

Luvarek Terminal by Essora Project.

- Native C++17 / Qt6 terminal for LUVAREK Desktop Environment, supporting X11, XLibre and Wayland.
- Clean, responsive interface that follows the system Qt theme, with original transparent terminal icon.
- Independent shell tabs, horizontal and vertical split panes, profile management, font and color scheme settings.
- Unlimited file-backed session scrollback, complete selection and direct copy of all history, search, zoom and multiline-paste confirmation.
- Bundled QTermWidget 2.1.0 engine with improved wide-line serialization and 64-bit history offsets.
- 12 interface languages: English, Spanish, Portuguese, French, German, Italian, Catalan, Hungarian, Russian, Arabic, Japanese and Chinese.
- Native dialog localization, translated desktop metadata, and an About dialog identifying Essora Project and GPLv3.
- Automatic Qt6 SDK detection, support for Essora Qt and stock Qt6, and a rootless DEB generator with packaging-only recovery.
- Source, build instructions, original third-party licenses, regression tests and screenshots included.
