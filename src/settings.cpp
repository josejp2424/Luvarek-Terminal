// Copyright (C) 2026 Essora Project
// SPDX-License-Identifier: GPL-3.0-only
#include "settings.h"
#include <QFontDatabase>
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QCryptographicHash>
#include <QTextStream>
#include <QSaveFile>
#include <QCoreApplication>
#include <QProcessEnvironment>
#include <pwd.h>
#include <unistd.h>
#include <array>

Profile::Profile() : font(QFontDatabase::systemFont(QFontDatabase::FixedFont)),
    foreground("#e6e9e5"), background("#1b202c") {
    font.setPointSize(11);
    font.setStyleHint(QFont::Monospace);
}
QString Settings::configPath() {
    return QDir(QStandardPaths::writableLocation(QStandardPaths::ConfigLocation))
        .filePath("luvarek-terminal/settings.conf");
}
Settings::Settings() : storage(configPath(), QSettings::IniFormat) { load(); }
void Settings::load() {
    profiles.clear();
    storage.beginGroup("profiles");
    for (const QString& name : storage.childGroups()) {
        storage.beginGroup(name);
        Profile p;
        p.font = storage.value("font", p.font).value<QFont>();
        p.scheme = storage.value("scheme", p.scheme).toString();
        p.foreground = QColor(storage.value("foreground", p.foreground.name()).toString());
        p.background = QColor(storage.value("background", p.background.name()).toString());
        if (!p.foreground.isValid()) p.foreground=QColor("#e6e9e5");
        if (!p.background.isValid()) p.background=QColor("#1b202c");
        p.shell = storage.value("shell").toString();
        p.scrollbar = qBound(0, storage.value("scrollbar", p.scrollbar).toInt(), 2);
        p.cursor = qBound(0, storage.value("cursor", p.cursor).toInt(), 2);
        p.margin = qBound(0, storage.value("margin",p.margin).toInt(), 24);
        p.blink = storage.value("blink", p.blink).toBool();
        p.bold = storage.value("bold", p.bold).toBool();
        p.bell = storage.value("bell", p.bell).toBool();
        p.confirmPaste = storage.value("confirmPaste",p.confirmPaste).toBool();
        p.scrollOnKey = storage.value("scrollOnKey",p.scrollOnKey).toBool();
        p.scrollOnOutput = storage.value("scrollOnOutput",p.scrollOnOutput).toBool();
        profiles.insert(name,p);
        storage.endGroup();
    }
    storage.endGroup();
    if (profiles.isEmpty()) profiles.insert("Default",Profile());
    current = storage.value("general/profile","Default").toString();
    if (!profiles.contains(current)) current = profiles.firstKey();
    showStatus = storage.value("general/status",true).toBool();
    showToolbar = storage.value("general/toolbar",true).toBool();
    confirmClose = storage.value("general/confirmClose",true).toBool();
    prompt.style=qBound(0,storage.value("prompt/style",0).toInt(),2);
    prompt.user=storage.value("prompt/user",false).toBool();
    prompt.host=storage.value("prompt/host",false).toBool();
    prompt.git=storage.value("prompt/git",false).toBool();
    welcome.enabled=storage.value("welcome/enabled",true).toBool();
    welcome.image=storage.value("welcome/image",true).toBool();
    welcome.path=storage.value("welcome/path").toString();
    welcome.size=qBound(64,storage.value("welcome/size",128).toInt(),256);
    welcome.fields=storage.value("welcome/fields",0x3ffu).toUInt() & 0x3ffu;
}
void Settings::save() {
    storage.setValue("general/profile",current);
    storage.setValue("general/status",showStatus);
    storage.setValue("general/toolbar",showToolbar);
    storage.setValue("general/confirmClose",confirmClose);
    storage.setValue("prompt/style",prompt.style);
    storage.setValue("prompt/user",prompt.user);storage.setValue("prompt/host",prompt.host);storage.setValue("prompt/git",prompt.git);
    storage.setValue("welcome/enabled",welcome.enabled);
    storage.setValue("welcome/image",welcome.image);
    storage.setValue("welcome/path",welcome.path);
    storage.setValue("welcome/size",welcome.size);
    storage.setValue("welcome/fields",welcome.fields);
    storage.remove("profiles");
    storage.beginGroup("profiles");
    for (auto it=profiles.cbegin(); it!=profiles.cend(); ++it) {
        const Profile &p=it.value();
        storage.beginGroup(it.key());
        storage.setValue("font",p.font); storage.setValue("scheme",p.scheme);
        storage.setValue("foreground",p.foreground.name()); storage.setValue("background",p.background.name());
        storage.setValue("shell",p.shell);
        storage.setValue("scrollbar",p.scrollbar); storage.setValue("cursor",p.cursor);
        storage.setValue("margin",p.margin); storage.setValue("blink",p.blink);
        storage.setValue("bold",p.bold); storage.setValue("bell",p.bell);
        storage.setValue("confirmPaste",p.confirmPaste);
        storage.setValue("scrollOnKey",p.scrollOnKey); storage.setValue("scrollOnOutput",p.scrollOnOutput);
        storage.endGroup();
    }
    storage.endGroup(); storage.sync();
}
const Profile &Settings::active() const { return profiles.constFind(current).value(); }
QString shellProgram(const Profile& p) {
    if (!p.shell.isEmpty() && QFileInfo(p.shell).isExecutable() && QFileInfo(p.shell).isFile()) return p.shell;
    const QString env = qEnvironmentVariable("SHELL");
    if (QFileInfo(env).isExecutable() && QFileInfo(env).isFile()) return env;
    if (const auto *pw = getpwuid(getuid())) {
        const auto shell = QString::fromLocal8Bit(pw->pw_shell);
        if (QFileInfo(shell).isExecutable() && QFileInfo(shell).isFile()) return shell;
    }
    return "/bin/sh";
}
static QString rgb(const QColor& c) { return QString("%1,%2,%3").arg(c.red()).arg(c.green()).arg(c.blue()); }
QString themeScheme(const Profile& p, const QPalette& palette) {
    if (p.scheme != "system" && p.scheme != "custom") return p.scheme;
    QColor bg=p.scheme=="custom"?p.background:palette.color(QPalette::Base);
    QColor fg=p.scheme=="custom"?p.foreground:palette.color(QPalette::Text);
    const bool dark = bg.lightness()<128;
    std::array<QColor,8> normal = dark ?
        std::array<QColor,8>{QColor("#212a2b"),QColor("#e06c75"),QColor("#a3be76"),QColor("#e5c07b"),QColor("#82aaff"),QColor("#c678dd"),QColor("#64c5ce"),QColor("#dce3e3")} :
        std::array<QColor,8>{QColor("#24282b"),QColor("#bd343d"),QColor("#507c28"),QColor("#916200"),QColor("#315aad"),QColor("#914094"),QColor("#187c82"),QColor("#e2e7e4")};
    QByteArray bytes;
    QTextStream s(&bytes,QIODevice::WriteOnly);
    s << "[General]\nDescription=Luvarek palette\nOpacity=1\n";
    auto entry=[&](const QString& name,const QColor& c){s<<"\n["<<name<<"]\nColor="<<rgb(c)<<"\n";};
    for (auto suffix : {"","Intense","Faint"}) {
        entry(QString("Background")+suffix,bg); entry(QString("Foreground")+suffix,fg);
        for(int i=0;i<8;++i) {
            QColor c=normal[i];
            if(QString(suffix)=="Intense") c=dark?c.lighter(125):c.darker(120);
            if(QString(suffix)=="Faint") c=QColor((c.red()+bg.red())/2,(c.green()+bg.green())/2,(c.blue()+bg.blue())/2);
            entry(QString("Color%1").arg(i)+suffix,c);
        }
    }
    s.flush();
    const QString dir=QStandardPaths::writableLocation(QStandardPaths::CacheLocation)+"/colors";
    if(!QDir().mkpath(dir)) return dark?"WhiteOnBlack":"BlackOnWhite";
    const QString path=dir+"/Luvarek-"+QString::fromLatin1(QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex().left(16))+".colorscheme";
    if(!QFile::exists(path)) {
        QSaveFile file(path); if(!file.open(QIODevice::WriteOnly) || file.write(bytes)!=bytes.size() || !file.commit())
            return dark?"WhiteOnBlack":"BlackOnWhite";
    }
    return path;
}
