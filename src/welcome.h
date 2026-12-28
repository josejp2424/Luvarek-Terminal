// Copyright (C) 2026 Essora Project
// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <QImage>
#include <QStringList>
class QScreen;
struct WelcomeSettings {
    bool enabled = true, image = true;
    QString path;
    int size = 128;
    unsigned fields = 0x3ff;
    bool operator!=(const WelcomeSettings& other) const {
        return enabled!=other.enabled || image!=other.image || path!=other.path
               || size!=other.size || fields!=other.fields;
    }
};
inline constexpr const char* welcomeFields[] = {
    "welcomeDate", "welcomeHost", "welcomeDistro", "welcomeKernel", "welcomeUptime",
    "shell", "welcomePackages", "welcomeResolution", "welcomeMemory", "welcomeAge"
};
void invalidateWelcomeInformationCache();
QImage readWelcomeImage(const QString& path, int size);
QStringList welcomeInformation(const WelcomeSettings&, const QString& shell, QScreen*);
