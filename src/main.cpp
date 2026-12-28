// Copyright (C) 2026 Essora Project
// SPDX-License-Identifier: GPL-3.0-only
#include "mainwindow.h"
#include "i18n.h"
#include "sessiontheme.h"
#include <QApplication>
#include <QTranslator>
#include <QLibraryInfo>
#include <QTextStream>
#include <QFileInfo>
#include <QTimer>
#include <QDir>
#include <QStandardPaths>
#include <cstdio>

int main(int argc,char**argv) {
    initTranslations();
    auto cliError=[](const QString& msg){fprintf(stderr,"luvarek-terminal: %s\n",qPrintable(msg));};
    Options opt;
    bool themeSnapshot=false;
    // Keep -e arguments intact, without invoking a shell or reinterpreting quoting.
    for(int i=1;i<argc;++i){
        QString a=QString::fromLocal8Bit(argv[i]);
        if(a=="--version"||a=="-v"||a=="-version"){std::printf("Luvarek Terminal %s\n",LUVAREK_VERSION);return 0;}
        if(a=="--help"||a=="-h"){
            std::puts(qPrintable(QString("Luvarek Terminal — Essora Project\n%1: luvarek-terminal [--working-directory DIR] [-T TITLE] [-geometry COLSxROWS] [-hold] [-e COMMAND [ARG...]]\n  --preferences   %2\n  --version       %3").arg(trL("usage"),trL("helpPreferences"),trL("helpVersion"))));return 0;}
        if(a=="-e"||a=="--execute"){
            for(++i;i<argc;++i)opt.command<<QString::fromLocal8Bit(argv[i]);
            if(opt.command.isEmpty()){cliError(trL("missingCommand"));return 2;}break;
        }
        if(a=="--preferences"||a=="--settings"){opt.preferences=true;continue;}
        if(a=="-hold"||a=="--hold"){opt.hold=true;continue;}
        if(a=="--theme-snapshot"){themeSnapshot=true;continue;}
        if(a=="--self-test"){opt.selfTest=true;continue;}
        if(a=="--working-directory"||a=="-T"||a=="-title"||a=="--title"||a=="-geometry"){
            if(i+1>=argc){cliError(trL("missingOption"));return 2;}
            auto v=QString::fromLocal8Bit(argv[++i]);
            if(a=="--working-directory")opt.directory=v;else if(a=="-geometry")opt.geometry=v;else opt.title=v;continue;
        }
        if(a.startsWith("--working-directory=")){opt.directory=a.section('=',1);continue;}
        if(a=="-name"||a=="-class"){if(i+1<argc)++i;continue;}
        // Permit explicit Qt backend in addition to normal automatic QPA selection.
        if(a=="-platform"&&i+1<argc){qputenv("QT_QPA_PLATFORM",argv[++i]);continue;}
        cliError(trL("unknownOption").arg(a));return 2;
    }
    if(!opt.directory.isEmpty()&&!QFileInfo(opt.directory).isDir()){cliError(trL("invalidDirectory"));return 2;}
    if(!opt.command.isEmpty()&&opt.command.first().contains('/')&&QFileInfo(opt.command.first()).isRelative()){
        const QDir base(opt.directory.isEmpty()?QDir::currentPath():opt.directory);
        opt.command[0]=base.absoluteFilePath(opt.command.first());
    }
    if(!opt.command.isEmpty()){
        const QString program=opt.command.first();
        const QString file=program.contains('/')?program:QStandardPaths::findExecutable(program);
        if(file.isEmpty()||!QFileInfo(file).isFile()||!QFileInfo(file).isExecutable()){
            cliError(trL("cannotExecute").arg(program));return 127;
        }
        opt.command[0]=file;
    }
    const auto inheritedTheme=SessionTheme::prepare();
    int qtArgc=1;QApplication app(qtArgc,argv);
    SessionTheme::apply(app,inheritedTheme);
    if(themeSnapshot){SessionTheme::printSnapshot(app);return 0;}
    app.setApplicationName("luvarek-terminal");app.setApplicationDisplayName("Luvarek Terminal");
    app.setOrganizationName("Essora Project");app.setDesktopFileName("org.essora.LuvarekTerminal");
    app.setApplicationVersion(LUVAREK_VERSION);app.setWindowIcon(QIcon(":/luvarek/icon.png"));
    QtDialogTranslator fallback;
    if(!fallback.isEmpty())app.installTranslator(&fallback);
    QTranslator qt;
    // Prefer the runtime's own Qt catalog, then the system Qt6 catalog.
    // The embedded fallback keeps ordinary dialog controls localized even
    // when a private Qt SDK has no translation package.
    const auto locale=QLocale::system();
    const auto locations=QStringList{QLibraryInfo::path(QLibraryInfo::TranslationsPath),QStringLiteral("/usr/share/qt6/translations")};
    bool loaded=false;
    for(const auto& dir:locations) {
        if(qt.load(locale,"qtbase","_",dir) ||
           (locale.language()==QLocale::Portuguese && qt.load("qtbase_pt_BR",dir))) {loaded=true;break;}
    }
    if(loaded)app.installTranslator(&qt);
    app.setLayoutDirection(locale.textDirection());
    const bool showcase=opt.selfTest && qEnvironmentVariableIsSet("LUVAREK_SHOWCASE_CAPTURE");
    if(showcase){
        // Documentation capture only. Normal launches always retain the desktop palette.
        QPalette p=app.palette();
        p.setColor(QPalette::Window,QColor("#343d47"));p.setColor(QPalette::WindowText,QColor("#e7ecee"));
        p.setColor(QPalette::Base,QColor("#252b35"));p.setColor(QPalette::AlternateBase,QColor("#303944"));
        p.setColor(QPalette::Text,QColor("#e7ecee"));p.setColor(QPalette::Button,QColor("#465766"));
        p.setColor(QPalette::ButtonText,QColor("#e7ecee"));p.setColor(QPalette::Highlight,QColor("#779d91"));
        p.setColor(QPalette::HighlightedText,QColor("#182423"));p.setColor(QPalette::Mid,QColor("#3e4b56"));
        app.setPalette(p);
    }
    if(opt.selfTest){
        if(!showcase && !qEnvironmentVariableIsSet("LUVAREK_WELCOME_TEST") && !qEnvironmentVariableIsSet("LUVAREK_PROMPT_TEST"))opt.command={"/bin/sh"};
        opt.directory=QDir::homePath();opt.hold=false;
        const QString demo=qEnvironmentVariable("LUVAREK_CAPTURE_WORKDIR");
        if(!demo.isEmpty()&&QFileInfo(demo).isDir())opt.directory=demo;
    }
    MainWindow window(opt);if(showcase)window.resize(900,490);window.show();window.initialSession();
    if(opt.selfTest)QTimer::singleShot(350,&window,&MainWindow::runSelfTest);
    return app.exec();
}
