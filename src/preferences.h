// Copyright (C) 2026 Essora Project
// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "settings.h"
#include <QDialog>
#include <QMap>
class QLabel; class QComboBox; class QFontComboBox; class QSpinBox; class QCheckBox; class QLineEdit; class QPushButton;

class Preferences : public QDialog {
public:
    explicit Preferences(Settings&, QWidget* parent=nullptr);
    void accept() override;
private:
    Settings& settings;
    QMap<QString,Profile> profiles;
    QString editing;
    QComboBox* profileBox; QComboBox* colors; QComboBox* scrollbar; QComboBox* cursor;
    QFontComboBox* font; QSpinBox *fontSize,*margin;
    QCheckBox *blink,*bold,*bell,*paste,*output,*status,*toolbar,*confirmClose;
    QLineEdit* shell;
    QComboBox* promptStyle;
    QCheckBox *promptUser,*promptHost,*promptGit;
    void loadPrompt(const PromptSettings&);
    QCheckBox *welcomeEnabled,*welcomeImage,*welcomeField[10];
    QLineEdit* welcomePath;
    QSpinBox* welcomeSize;
    QLabel* welcomePreview;
    QWidget* welcomeFieldsBox;
    QPushButton *welcomeChooseButton,*welcomeDefaultButton;
    void loadWelcome(const WelcomeSettings&);
    void updateWelcome();
    WelcomeSettings collectWelcome() const;
    QPushButton *front,*back,*removeProfile;
    QColor foreground,background;
    void loadProfile(const QString&);
    bool storeProfile();
    void fillProfiles(const QString&);
    void updateColors();
    void updateButtons();
};
