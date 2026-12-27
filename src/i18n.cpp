// Copyright (C) 2026 Essora Project
// SPDX-License-Identifier: GPL-3.0-only
#include "i18n.h"
#include <QFile>
#include <QHash>
#include <QLocale>
#include <QTextStream>
#include <QStringList>
#include <QJsonDocument>

static QHash<QString, QString> messages;
void initTranslations() {
    QFile f(":/luvarek/strings.tsv");
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return;
    QTextStream in(&f);
    const auto langs = in.readLine().split('\t');
    const auto lang = QLocale::system().name().section('_',0,0);
    int index = langs.indexOf(lang);
    if (index < 1) index = 1;
    while (!in.atEnd()) {
        const auto cols = in.readLine().split('\t');
        if (cols.size() < 2) continue;
        messages.insert(cols.first(), index < cols.size() && !cols[index].isEmpty() ? cols[index] : cols[1]);
    }
}
QString trL(const char *key) { return messages.value(QString::fromUtf8(key), QString::fromUtf8(key)); }

QString profileDisplayName(const QString &name) {
    return name == QStringLiteral("Default") ? trL("defaultProfile") : name;
}
QString schemeDisplayName(const QString &name) {
    const QByteArray key = (QStringLiteral("scheme") + name).toUtf8();
    const QString translated = trL(key.constData());
    return translated == QString::fromUtf8(key) ? name : translated;
}
QtDialogTranslator::QtDialogTranslator(QObject *parent): QTranslator(parent) {
    QFile f(QStringLiteral(":/luvarek/qt-fallback.json"));
    if (f.open(QIODevice::ReadOnly))
        entries=QJsonDocument::fromJson(f.readAll()).object().value(
            QLocale::system().name().section('_',0,0)).toObject();
}
QString QtDialogTranslator::translate(const char* context, const char* sourceText, const char*, int) const {
    return entries.value(QString::fromUtf8(context)).toObject().value(
        QString::fromUtf8(sourceText)).toString();
}
