// Copyright (C) 2026 Essora Project
// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <QString>
#include <QPalette>

class QApplication;

namespace SessionTheme {
// Data-only snapshot, compatible with ROX-Filer2-QT's theme handoff.
struct Snapshot {
    QString palette, style, font, icons;
    bool valid() const;
};
QString encodePalette(const QPalette&);
bool decodePalette(const QString&, QPalette&);
// Resolve the ordinary Qt environment (or collect the desktop user's theme as
// an unprivileged process) before any Qt platform/style plugins are loaded.
Snapshot prepare();
void apply(QApplication&, const Snapshot&);
void printSnapshot(QApplication&);
}
