# Luvarek Terminal 1.0.6

**LUVAREK Desktop Environment — by Essora Project**

*Freedom to Create. Freedom to Explore.*

Independent native C++17 / Qt6 terminal emulator based on QTermWidget 6.
Uses the user's Qt palette and window manager, without forcing Fusion, GTK,
a dark palette or a particular compositor. Can run standalone outside Luvarek.

## Screenshots

**Modern prompt — home icon, directory and Git branch**

![Modern prompt](docs/screenshots/modern-prompt.png)

**Fastfetch — SIXEL**

![Fastfetch SIXEL image](docs/screenshots/fastfetch.png)

**Fastfetch — Kitty graphics with transparency**

![Fastfetch Kitty image](docs/screenshots/fastfetch-kitty.png)

**Split terminals and About**

![Luvarek Terminal](docs/screenshots/terminal.png)

![Luvarek Terminal — About](docs/screenshots/terminal-about.png)

**Customizable welcome**

![Welcome preferences](docs/screenshots/welcome-preferences.png)

Actual application captures rendered using Qt's offscreen platform. The three
new screenshots use an isolated dark demo palette and real Bash/Fastfetch
sessions; the installed application always respects the desktop theme.
Regenerate them with `python3 tests/showcase.py ./build/luvarek-terminal`.

## Build on Essora GNU/Linux (preferred)

Luvarek Terminal 1.0.6 embeds QTermWidget 2.1.0, its keyboard layouts,
color schemes and translated search UI. It builds the terminal engine
with the **same Qt6 SDK** used by the application. There is no need to
install another Qt or a separate QTermWidget library/data package.

If the Essora SDK is installed under `/opt/essora/qt6`:

    ./build.sh

Or explicitly:

    ./build.sh --qt-prefix /opt/essora/qt6

Both commands create a DEB in `dist/` when running on Debian/Devuan.
The packager inspects the installed executable's actual runtime libraries
and looks up their installed Debian package owners (including Essora Qt).
It now creates a local DEB even when usable manually installed libraries
have no Debian package owner. Such libraries are listed in
`/usr/share/doc/luvarek-terminal/local-runtime.txt`; they are not bundled
or invented as stock Debian package dependencies. The selected Qt runtime
must be installed on the destination computer. Missing runtime libraries
are still an error. Use `--strict-deps` for packages intended for release.

The compiler and packaging stages are independent. If the compiler has
already finished, run either of the following without compiling again:

    ./build.sh --deb-only
    ./package-deb.sh

The script `package-deb.sh` also works with a compiled older Luvarek source
tree; the DEB version comes from its actual CMake build.
For a different existing build directory, use `--build-dir PATH`.
The script validates the archive and prints its absolute path.
The package maintainer is Essora Project. For formal Debian archive submissions,
set `LUVAREK_MAINTAINER_EMAIL` to the official project contact address.

Required tools: C++17 compiler, cmake 3.18+, make, binutils, dpkg-dev
for packaging, zlib development files, and a complete Qt6 SDK (Qt 6.6 or later, including
Qt6Config.cmake, headers, moc, uic and rcc). On Devuan, if needed:

    sudo apt install build-essential cmake dpkg-dev zlib1g-dev

A private Qt SDK must also have its normal platform and graphics development
dependencies. No lxqt-build-tools, libqtermwidget-dev, qtermwidget-data,
Qt6LinguistTools or separate system Qt6 is required for the default build.
Zlib development headers are required for compressed Kitty RGB/RGBA transfers.
libutf8proc is optional; upstream libc width handling is used when it is absent.

An unpackaged private Qt SDK may also be selected. The DEB will list any
unregistered runtime paths in its local-runtime documentation:

    ./build.sh --qt-prefix /path/to/qt6

For a portable release requiring fully tracked dependencies, use:

    ./build.sh --strict-deps

You can explicitly supply a valid Debian dependency list via
`LUVAREK_DEB_DEPENDS` if package ownership cannot be inferred but you know
the correct package names.

If `/opt/essora/qt6` exists but the SDK's CMake configuration is missing,
the script stops with a precise error instead of silently falling back to
a different Qt installation. To select the stock Qt explicitly, use
`--system-qt`.

## Build on Devuan Excalibur / Debian Trixie with system Qt6

    sudo apt install build-essential cmake dpkg-dev zlib1g-dev qt6-base-dev qt6-wayland
    ./build.sh --system-qt
    sudo apt install ./dist/luvarek-terminal_1.0.6_$(dpkg --print-architecture).deb

No root is needed for compilation or .deb creation. The script does not run
lintian, alter alternatives, install files globally, or require systemd.
The executable is `luvarek-terminal`; it does not replace EssoraTerm,
xterm or x-terminal-emulator.

## Other distributions

Install cmake, a C++17 compiler, zlib development files and Qt6 Widgets development files.
Then run:

    ./build.sh --system-qt --no-deb
    sudo cmake --install build

Or use CMake directly with any valid installation prefix:

    cmake -S . -B build -DCMAKE_INSTALL_PREFIX=/usr
    cmake --build build
    sudo cmake --install build

The bundled QTermWidget source is required because it includes Luvarek's
unlimited-history and complete-selection improvements. Qt6 itself is still
independent: any compatible Qt6 SDK, including the system SDK or a private
Essora Qt6 prefix, can be used. External QTermWidget linking is no longer
supported.

## Running and testing

    luvarek-terminal
    luvarek-terminal --working-directory /tmp
    luvarek-terminal -T "Build console" -hold -e make -j2
    luvarek-terminal --preferences
    luvarek-terminal --version

A single executable uses the normal Qt platform selection. Test explicitly
in an actual X11/XLibre or Wayland session with:

    QT_QPA_PLATFORM=xcb luvarek-terminal
    QT_QPA_PLATFORM=wayland luvarek-terminal

Qt platform plugins and a running corresponding display server are required.
On Wayland the compositor controls window placement; the app requests centered
initial geometry and remembers dimensions, but cannot force absolute position.

`tests/smoke.sh ./build/luvarek-terminal` exercises a real PTY, tabs,
nested split panes and closing a pane in an isolated config. The test uses the
offscreen Qt platform by default; run inside each actual desktop for GUI tests.

## Native theme integration, including administrative sessions

The terminal follows the desktop user's active Qt palette and font. A normal
launch keeps the platform theme chosen by the desktop. When elevated with
sudo, pkexec, doas or su/gksu, the application attempts to identify the
original graphical user and resolve their theme in an unprivileged process.
Only the palette, font, style name and icon theme name are transferred; the
ROX-Filer2-QT data-only theme handoff is also accepted.

The root process retains its own settings, home and permissions. It does not
load private user Qt style plugins or private Kvantum configurations. A matching
system-installed style or icon theme is reused when available, while the
captured palette and font remain useful if the exact style is unavailable.
No Fusion or fixed dark theme is imposed. If the original graphical user
cannot be identified or their theme cannot be resolved, Qt's native theme is
used instead. Custom terminal color profiles remain independent of the
system palette. Access to the X11/Wayland display must still be permitted by
the desktop and the elevation mechanism; this feature grants no privileges.

For diagnostics, `luvarek-terminal --theme-snapshot` prints the resolved Qt
palette, style, icon theme and font without opening a terminal window.

## Inline graphics and Fastfetch

Luvarek Terminal decodes SIXEL DCS raster graphics and the direct-data subset
of the Kitty graphics protocol in the bundled terminal engine. Images are
placed in terminal cells and move with session history; normal text writes
and erasure replace tiles. No KDE or Kitty installation is required. SIXEL
and cell/pixel size queries are advertised with normal terminal replies.

Fastfetch can use either protocol (its own image encoder must be available):

    fastfetch --logo /path/to/logo.png --logo-type sixel
    fastfetch --logo /path/to/logo.png --logo-type kitty

In an existing Fastfetch configuration, explicitly add the type to the logo:

```json
"logo": {
    "type": "sixel",
    "source": "$HOME/.config/fastfetch/png/void.png",
    "height": 16
}
```

Fastfetch versions that select graphics by known emulator names may not
automatically recognize Luvarek. Use an explicit type rather than relying
on auto detection. Luvarek identifies itself honestly and does not pretend
to be another terminal. If needed, pass `--pipe false` to Fastfetch.

The Kitty subset supports PNG, RGB and RGBA, chunked direct transmission,
zlib-compressed RGB/RGBA, basic transmit/place/query and image-ID deletion.
File path, temporary-file and shared-memory transfers are intentionally
rejected, so untrusted programs cannot ask a privileged terminal to open
local files. Advanced Kitty animation, layering, pixel offsets and placement
IDs, and the complete DEC SIXEL mode set are not implemented. Graphics are
bounded to 4096 pixels per dimension, 4 million decoded pixels and 16 MiB
encoded payload; each screen retains up to 64 MiB or 128 rendered images.
Evicted graphics may disappear from older scrollback, but unlimited text
history is unchanged.

## Optional prompt

Preferences → Prompt offers **Keep shell prompt** (default), **Classic** and
**Modern (Powerline)** for new interactive Bash sessions. Modern provides a
home icon, native Powerline separators, optional user, host and Git branch,
and a distinct root segment. The graphics for the home icon and separator
are drawn by Luvarek, so no Nerd Font, Starship or Powerline dependency is
required. Colors are taken from the active Qt palette (including GTK3 themes
when the Qt desktop theme bridge is installed), with contrast checks for text.

Changes apply to new tabs and split panes. Existing sessions keep their current
shell and prompt. The integration uses a private per-pane Bash rc file that
sources the ordinary user .bashrc, preserves its PROMPT_COMMAND hooks and
does not write to the user's shell configuration. Choosing Classic or Modern
explicitly replaces PS1; keep the default if you prefer an existing Starship
or custom prompt. Other shells and explicit commands with -e are unaffected.

## Keyboard shortcuts

- Ctrl+Shift+T / W — new / close tab
- Ctrl+Shift+Q — close pane
- Ctrl+Shift+H / J — split left/right or top/bottom
- Ctrl+Shift+C / V / A — copy, paste, select all
- Ctrl+Shift+F — search
- Ctrl+Shift+P — preferences
- Ctrl+Shift+M — toggle quick toolbar buttons (menu remains accessible)
- Ctrl+PageUp / PageDown — switch tabs
- Ctrl+Plus / Minus / 0 — zoom
- F11 — fullscreen
- Ctrl+click on links — open supported URL in default handler

The menu contains profile selection, clear, search, preferences, About and
window actions. The terminal also has a context menu. The default profile
follows the active Qt palette; custom foreground/background and engine-provided
color schemes are available. Profiles are selected in Preferences or the menu.
Existing panes keep their profile and update its visual settings when edited.
A shell change applies to newly started terminals, not running processes.

## Configuration

Settings: `~/.config/luvarek-terminal/settings.conf` (respects XDG_CONFIG_HOME).
Color schemes generated from Qt palettes are cached under XDG_CACHE_HOME.
Configuration is independent of EssoraTerm and the rest of Luvarek.
Shell is selected from profile, $SHELL, account default, or /bin/sh.
Foreground job detection uses the engine's PTY process information.
A shell running only background jobs can be closed without a prompt.
The app doesn't automatically migrate the old GTK preferences: QTermWidget
and VTE have different cursor/selection color and scrolling capabilities.
QTermWidget currently handles selection and cursor colors; exact VTE-specific
overrides, separate scrollbar width, and scroll-on-key behavior are not exposed
by this application. History, palette, cursor shape/blink, font, scrollbar
position, visual bell, bold color intensity and scroll on output are supported.

## Welcome image and system information

By default, every new interactive tab or split pane shows the Luvarek Terminal
logo beside date, host, distribution, kernel, uptime, shell, installed packages,
screen resolution, memory and OS Age (estimated from filesystem timestamps). In **Preferences → Welcome**,
turn off the whole welcome, hide only the image, choose a personal PNG/JPEG/WebP
(when supported by the Qt image plugins), set its size from 64 to 256 logical
pixels, or select any of the ten information fields individually. Images retain
their proportions and transparency. Files above 32 MiB, 8192 pixels per dimension,
or 16 million decoded pixels are rejected; a missing saved image falls back to
the built-in logo.

Press **Save** to refresh the original welcome in each existing pane while its
rows are still intact on the live terminal screen. The updated welcome uses fresh
system information. Images and individual fields can be changed or hidden, and
the full welcome can be disabled or restored. The shell process, cursor, tabs,
divisions, command output and history are not restarted or cleared. Shorter
welcomes leave the original space blank so the shell prompt cannot be displaced.
If an expanded welcome will not fit, the original was overwritten or scrolled
into history, or a pane was started without a welcome, the current terminal can
offer a new tab with the saved settings. Existing output stays unchanged;
new sessions always use the new configuration. Explicit commands started with
`-e` are never modified.

The image is rendered in the actual terminal cells, travels with scrollback
and disappears from cells overwritten by terminal output. Welcome information
is regular copyable terminal text. The clipboard copies text, not bitmap pixels.
This native welcome feature does not implement arbitrary inline graphics
protocols such as Sixel or Kitty graphics.

No shell startup files are edited, and no Fastfetch or Neofetch dependency is
required. If your own shell already runs an ASCII system-information script,
disable either that script yourself or Luvarek's welcome to avoid duplicate
information. Package counts are detected on Debian/Devuan, Arch and Void
(when the corresponding package database or native query is available).
System age is estimated from filesystem creation metadata; unsupported
or inaccessible values are shown as unavailable. No elevated privileges
are requested.

Run the regression test for the native image, text, scrollback and settings:

    python3 tests/welcome.py ./build/luvarek-terminal

## Unlimited history and clipboard

Each shell pane keeps its scrollback in temporary files under the user cache
directory (or temporary directory if the cache directory is unavailable).
There is no configured maximum number of history lines. Previous numeric
profile limits are ignored, and Preferences displays **Unlimited** instead
of a maximum-line spin box. History is session-local, not a persistent log:
closing a pane or explicitly clearing its history removes its scrollback.
Programs using the alternate terminal screen (such as full-screen editors)
have their own screen; return to the normal shell to select its scrollback.
Available filesystem space and the terminal/clipboard platform's addressing
and memory limits still apply.

Right-click a terminal and choose **Select all** (Ctrl+Shift+A), then **Copy**
(Ctrl+Shift+C). The selection includes the entire scrollback and current
screen, not only the visible lines. **Copy all history** performs both actions
at once. In programs that capture mouse input, use Shift+right-click to open
the terminal menu. Each pane has its own history and selection.

Run the full-history regression test (including migration from an old 10-line profile):

    tests/history.sh ./build/luvarek-terminal
    LUVAREK_HISTORY_TEST_LINES=1005000 tests/history.sh ./build/luvarek-terminal

The large test produces and checks every payload line through the real PTY,
including the first and last marker, via both clipboard paths. The test uses
temporary directories and the offscreen Qt platform by default.

## Languages

English (default), Spanish, Portuguese, French, German, Italian, Catalan,
Hungarian, Russian, Arabic, Japanese and Chinese (Simplified).
The interface follows the system language automatically, including Arabic
right-to-left layout. Application and bundled search/dialog strings are
localized, and an embedded Qt dialog catalog covers common controls when
the chosen Qt SDK has no translation data. The system's native dialog
toolkit, shell commands and output are outside the emulator's translations.

## License

Application: **GNU GPL version 3 (GPL-3.0-only)**.
Copyright © 2026 Essora Project. The bundled engine's GPL-2.0-or-later
terms allow distribution under GPLv3, and its original notices and
individual compatible licenses remain intact. Native Qt dialog translation
data is credited in `licenses/QT-TRANSLATIONS` and its editable source is
under `translations/`.
Original EssoraTerm notices are preserved in `licenses/`; the old GTK/xterm
code and old binary packages are not included. QTermWidget is bundled as a private static library by default, with full
upstream sources and copyright/license notices in third_party/. See
third_party/QTERMWIDGET-NOTICE.md.
