// Copyright (C) 2026 Essora Project
// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <QString>
#include <QTranslator>
#include <QJsonObject>
void initTranslations();
QString trL(const char *key);
QString profileDisplayName(const QString &name);
QString schemeDisplayName(const QString &name);

class QtDialogTranslator final : public QTranslator {
public:
    explicit QtDialogTranslator(QObject *parent=nullptr);
    bool isEmpty() const override { return entries.isEmpty(); }
    QString translate(const char* context, const char* sourceText,
                      const char* disambiguation=nullptr, int n=-1) const override;
private:
    QJsonObject entries;
};
