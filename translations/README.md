# Interface translations

The TSV catalog is the editable source for the Luvarek application, desktop
metadata, CLI help/errors, profile names, and descriptive color-scheme names.
It covers English, Spanish, Portuguese, French, German, Italian, Catalan,
Hungarian, Russian, Arabic, Japanese and Chinese (Simplified).

The bundled QTermWidget's TS catalogs remain under
`third_party/qtermwidget/lib/translations/` with their original attribution.
Incomplete supported catalogs and a French placeholder were corrected, and their corresponding
QM files regenerated. English is QTermWidget's source language.

The editable `qt-fallback.json` is a selected subset of QtBase dialog and
widget strings, extracted from the locally installed Debian Qt6
`qt6-translations-l10n` catalogs and completed for missing entries. It is
used when the selected Qt runtime has no translation data for a control.
Portuguese uses the Brazilian Portuguese QtBase catalog; Chinese uses the
Simplified Chinese catalog. Copyright and original GPLv3 with Qt exception
terms are retained in `licenses/QT-TRANSLATIONS`. Upstream source:
https://download.qt.io/archive/qt/ (qttranslations submodule).
The JSON is the editable source of the embedded subset.

Qt's own current catalogs are preferred when present. Shell output, user
profile names, paths and proper names are not translated by this emulator.
Native system dialogs may follow their own toolkit's locale.
