# Bundled QTermWidget

Upstream: https://github.com/lxqt/qtermwidget — release 2.1.0
Source archive: https://deb.debian.org/debian/pool/main/q/qtermwidget/qtermwidget_2.1.0.orig.tar.xz

The complete upstream source tree, authors, and license files are included.
The upstream source is licensed GPL-2.0-or-later, with compatible licenses for
individual source files; see the original upstream LICENSE, LICENSE.LGPL2+,
LICENSE.BSD-3-clause and headers.

Luvarek Terminal embeds the engine as a static library using a separate
CMake integration, disables Q_PLUGIN_METADATA in qtermwidget.h for the
private non-plugin build, and embeds upstream keytabs, color schemes and
translations through the Qt resource system. Luvarek also modifies
History.cpp/.h, Screen.cpp/.h, ScreenWindow.cpp/.h and qtermwidget.cpp/.h
to support file-backed unlimited scrollback, 64-bit offsets, complete
linear selection, safe wide-line serialization and native context menus.
Version 1.0.5 also modifies Character.h, History.cpp/.h, Screen.cpp/.h,
TerminalDisplay.cpp, Emulation.h and qtermwidget.cpp/.h to render the startup image as
cell tiles that travel with normal screen and history contents. The welcome
can be refreshed in-place only when its original live rows remain intact;
no old scrollback or shell cursor state is rewritten. The optional utf8proc dependency is discovered by pkg-config;
otherwise the upstream libc width fallback is used.

The compiled QM translation files originate from Debian's
qtermwidget-data 2.1.0-1 package. The French, German, Hungarian, Japanese and
Simplified Chinese catalogs were completed for this release and regenerated
from the included TS source files (under qtermwidget/lib/translations).
The bundled translations are loaded before any external QTermWidget catalogs.
They can be regenerated with Qt6 lrelease from the corresponding TS files.
The complete modified upstream source tree is distributed with this source package.

Version 1.0.6 adds the original Essora Project InlineGraphics decoder, protocol
handling and bounded image registry, cell-size reporting, and native Powerline
glyph rendering. Existing third-party notices and licenses are retained.
