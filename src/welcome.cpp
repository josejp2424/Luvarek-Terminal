// Copyright (C) 2026 Essora Project
// SPDX-License-Identifier: GPL-3.0-only
#include "welcome.h"
#include "i18n.h"
#include <QImageReader>
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QDateTime>
#include <QLocale>
#include <QSysInfo>
#include <QScreen>
#include <QRegularExpression>
#include <QProcess>
#include <QStandardPaths>
#include <array>

QImage readWelcomeImage(const QString& path, int size) {
    const QString name = path.isEmpty() ? QStringLiteral(":/luvarek/icon.png") : path;
    const QFileInfo file(name);
    if (!file.isFile() || file.size() > 32*1024*1024) return {};
    QImageReader reader(name);
    reader.setAutoTransform(true);
    const QSize original=reader.size();
    if (!original.isValid() || original.isEmpty() || original.width()>8192 ||
        original.height()>8192 || qint64(original.width())*original.height()>16000000) return {};
    // Bound file decoding and the retained image; preserve transparency and aspect ratio.
    const int limit=qBound(64,size,256);
    if(original.width()>limit || original.height()>limit)
        reader.setScaledSize(original.scaled(limit,limit,Qt::KeepAspectRatio));
    auto image=reader.read();
    if(!image.isNull()) image=image.scaled(limit,limit,Qt::KeepAspectRatio,Qt::SmoothTransformation);
    return image;
}
static QByteArray contents(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly)?f.readAll():QByteArray();
}
static QString packageCountCache;
static bool packageCountCached=false;
void invalidateWelcomeInformationCache() { packageCountCached=false; }
static QString packageCount() {
    // Cached for the process: avoid rescanning the installed package database per split.
    if(packageCountCached)return packageCountCache;
    packageCountCache=[] {
        const auto db=contents("/var/lib/dpkg/status");
        if(!db.isEmpty()) {
            int count=0;
            for(const auto& line:db.split('\n')) if(line=="Status: install ok installed") ++count;
            return QLocale().toString(count);
        }
        QDir pacman("/var/lib/pacman/local");
        if(pacman.exists()) {
            return QLocale().toString(pacman.entryList(QDir::Dirs|QDir::NoDotAndDotDot).size());
        }
        // Optional native Void package query, used only if installed. No shell invocation.
        const auto xbps=QStandardPaths::findExecutable("xbps-query");
        if(!xbps.isEmpty()) {
            QProcess query;
            query.start(xbps,{"-l"});
            if(query.waitForStarted(100) && query.waitForFinished(350) && query.exitCode()==0) {
                int n=0;
                for(const auto& line:query.readAllStandardOutput().split('\n'))
                    if(line.startsWith("ii ")) ++n;
                return QLocale().toString(n);
            }
            if(query.state()!=QProcess::NotRunning) { query.kill(); query.waitForFinished(100); }
        }
        return QString();
    }();
    packageCountCached=true;
    return packageCountCache;
}
static QString duration(qint64 seconds) {
    return trL("welcomeDuration").arg(QLocale().toString(seconds/86400))
        .arg(QLocale().toString((seconds/3600)%24)).arg(QLocale().toString((seconds/60)%60));
}
static QString safe(QString s) {
    // Data is displayed as plain terminal cells, never interpreted as escape sequences.
    s.replace(QRegularExpression("[\\x00-\\x1f\\x7f]")," ");
    return s.trimmed().left(512);
}
QStringList welcomeInformation(const WelcomeSettings& w, const QString& shell, QScreen* screen) {
    std::array<QString,10> v;
    const QLocale locale;
    if(w.fields&1) v[0]=locale.toString(QDateTime::currentDateTime(),QLocale::ShortFormat);
    if(w.fields&2) v[1]=QSysInfo::machineHostName();
    if(w.fields&4) v[2]=QSysInfo::prettyProductName();
    if(w.fields&8) v[3]=QSysInfo::kernelVersion();
    if(w.fields&16) {
        bool ok=false;
        const auto up=contents("/proc/uptime").split(' ').value(0).toDouble(&ok);
        if(ok&&up>=0) v[4]=duration(qint64(up));
    }
    v[5]=shell;
    if(w.fields&64) v[6]=packageCount();
    if(screen && (w.fields&128)) {
        const QSize res=screen->size()*screen->devicePixelRatio();
        v[7]=QString("%1 × %2").arg(res.width()).arg(res.height());
    }
    if(w.fields&256) {
        qint64 total=0,available=-1;
        for(const auto& line:contents("/proc/meminfo").split('\n')) {
            const auto values=line.simplified().split(' ');
            if(values.size()<2) continue;
            if(values[0]=="MemTotal:") total=values[1].toLongLong();
            if(values[0]=="MemAvailable:") available=values[1].toLongLong();
        }
        if(total>0&&available>=0&&available<=total) {
            constexpr double gib=1024.0*1024.0;
            v[8]=QString("%1 / %2 GiB").arg(locale.toString((total-available)/gib,'f',1),
                                            locale.toString(total/gib,'f',1));
        }
    }
    if(w.fields&512) {
        // A filesystem creation timestamp is an estimate, not an exact installation date.
        auto birth=QFileInfo("/").birthTime();
        if(!birth.isValid())birth=QFileInfo("/etc/machine-id").birthTime();
        if(birth.isValid()&&birth<=QDateTime::currentDateTime())
            v[9]=trL("welcomeDays").arg(locale.toString(birth.daysTo(QDateTime::currentDateTime())));
    }
    QStringList lines;
    for(unsigned i=0;i<v.size();++i) if(w.fields&(1u<<i)) {
        const QString value=safe(v[i]);
        lines<<trL(welcomeFields[i])+": "+(value.isEmpty()?trL("welcomeUnavailable"):value);
    }
    return lines;
}
