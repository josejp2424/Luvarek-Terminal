// Copyright (C) 2026 Essora Project
// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "settings.h"
#include <QMainWindow>
#include <QPointer>
#include <QStringList>
#include <QHash>
#include <QSet>
#include <functional>
#include <QKeySequence>
class QAction; class QTabWidget; class QSplitter; class QLabel; class QTermWidget; class QToolButton;

struct Options {
    QString directory, title, geometry;
    QStringList command;
    bool hold=false, preferences=false, selfTest=false;
};
class MainWindow : public QMainWindow {
public:
    explicit MainWindow(const Options&);
    void initialSession();
    void openPreferences();
    void runSelfTest();
protected:
    void closeEvent(QCloseEvent*) override;
    void changeEvent(QEvent*) override;
private:
    Options options;
    Settings settings;
    QTabWidget* tabs=nullptr;
    QWidget* controls=nullptr;
    QLabel *directoryLabel,*detailsLabel;
    QHash<QString,QAction*> actions;
    QHash<QWidget*,QPointer<QTermWidget>> activePane;
    QHash<QTermWidget*,QString> profileFor;
    QHash<QTermWidget*,QString> programFor;
    QHash<QTermWidget*,int> zoomFor;
    QSet<QTermWidget*> commands;
    QSet<QTermWidget*> ended;
    QSet<QTermWidget*> held;
    bool closing=false;
    QTermWidget* currentTerminal() const;
    QTermWidget* makeTerminal(QWidget*,const QString&,const QString&,const QStringList&,bool);
    void newTab(const QString& profile=QString(),const QString& dir=QString(),const QStringList& command={},bool hold=false);
    void split(Qt::Orientation);
    void insertWelcome(QTermWidget*);
    bool refreshWelcomes(bool offerNewTab);
    void closePane(QTermWidget*,bool force=false);
    void closeTab(int);
    bool confirm(const QList<QTermWidget*>&);
    void updateTab(QTermWidget*);
    void updateStatus();
    void applyProfile(QTermWidget*);
    void applyAll();
    QAction* action(const char*,const QKeySequence&,const QString&,const std::function<void()>&);
    void contextMenu(QTermWidget*,const QPoint&);
    void about();
    void selectAll();
    void zoom(int);
    void toggleToolbar();
    void toggleStatus();
    void saveGeometrySettings();
};
