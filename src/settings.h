// Copyright (C) 2026 Essora Project
// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <QColor>
#include <QFont>
#include <QPalette>
#include <QString>
#include <QSettings>
#include <QMap>
#include "welcome.h"

struct Profile {
    QFont font;
    QString scheme = "system";
    QColor foreground, background;
    QString shell;
    int scrollbar = 2, cursor = 0, margin = 6;
    bool blink = true, bold = true, bell = false, confirmPaste = true, scrollOnKey = true, scrollOnOutput = false;
    Profile();
};
struct PromptSettings {
    int style=0; // 0 system (unchanged), 1 classic, 2 modern
    bool user=false, host=false, git=false;
};
class Settings {
public:
    Settings();
    QSettings storage;
    QString current;
    QMap<QString, Profile> profiles;
    bool showStatus = true, showToolbar = true;
    bool confirmClose = true;
    WelcomeSettings welcome;
    PromptSettings prompt;
    void load();
    void save();
    const Profile &active() const;
    static QString configPath();
};
QString shellProgram(const Profile&);
QString themeScheme(const Profile&, const QPalette&);
