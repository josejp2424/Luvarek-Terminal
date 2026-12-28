// Copyright (C) 2026 Essora Project
// SPDX-License-Identifier: GPL-3.0-only
#include "mainwindow.h"
#include "preferences.h"
#include "i18n.h"
#include <qtermwidget.h>
#include <qtermwidget_version.h>
#include <QApplication>
#include <QClipboard>
#include <QMouseEvent>
#include <QTabWidget>
#include <QTabBar>
#include <QSplitter>
#include <QLabel>
#include <QAction>
#include <QMenu>
#include <QToolButton>
#include <QStatusBar>
#include <QMessageBox>
#include <QFrame>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>
#include <QTimer>
#include <QCloseEvent>
#include <QKeySequence>
#include <QFontMetrics>
#include <QDesktopServices>
#include <QProcessEnvironment>
#include <QRegularExpression>
#include <QUrl>
#include <QScreen>
#include <QDebug>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QPainter>
#include <QPainterPath>
#include <QScrollBar>
#include <QCheckBox>
#include <QComboBox>
#include <QTemporaryFile>
#include <QFile>
#include <QSpinBox>
#include <QLineEdit>
#include <memory>
#include <cmath>

static QIcon icon(const QString& name) {
    QIcon native=QIcon::fromTheme(name);if(!native.isNull())return native;
    // Small monochrome fallbacks remain readable with native light/dark themes.
    if(name!="tab-new"&&name!="edit-find"&&name!="preferences-system")return {};
    QPixmap pix(36,36);pix.setDevicePixelRatio(2);pix.fill(Qt::transparent);
    QPainter p(&pix);p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(QApplication::palette().color(QPalette::ButtonText),1.55,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
    if(name=="tab-new"){p.drawLine(QPointF(9,3),QPointF(9,15));p.drawLine(QPointF(3,9),QPointF(15,9));}
    else if(name=="edit-find"){p.drawEllipse(QPointF(7.5,7.5),4.4,4.4);p.drawLine(QPointF(11,11),QPointF(15,15));}
    else {
        p.drawEllipse(QPointF(9,9),2.3,2.3);
        QPainterPath gear;
        for(int k=0;k<32;++k){const double a=6.283185307179586*k/32.0;const double r=((k%4==0)||(k%4==3))?6.8:5.6;
            QPointF point(9+r*std::cos(a),9+r*std::sin(a));if(k==0)gear.moveTo(point);else gear.lineTo(point);}
        gear.closeSubpath();p.drawPath(gear);
    }
    return QIcon(pix);
}
static QString validDir(const QString& path) {
    return !path.isEmpty()&&QFileInfo(path).isDir()?QDir(path).absolutePath():QDir::homePath();
}
MainWindow::MainWindow(const Options& o):options(o) {
    setWindowTitle("Luvarek Terminal");setWindowIcon(QIcon(":/luvarek/icon.png"));
    setMinimumSize(320,220);
    tabs=new QTabWidget(this);tabs->setDocumentMode(true);tabs->setMovable(true);tabs->setTabsClosable(true);
    tabs->setElideMode(Qt::ElideMiddle);tabs->setUsesScrollButtons(true);setCentralWidget(tabs);
    tabs->tabBar()->setExpanding(false);
    connect(tabs,&QTabWidget::tabCloseRequested,this,&MainWindow::closeTab);
    connect(tabs,&QTabWidget::currentChanged,this,[this]{ if(auto *t=currentTerminal())t->setFocus();updateStatus();});
    auto *newAct=action("newTab",QKeySequence("Ctrl+Shift+T"),"tab-new",[this]{newTab();});
    action("closeTab",QKeySequence("Ctrl+Shift+W"),"tab-close",[this]{closeTab(tabs->currentIndex());});
    action("closePane",QKeySequence("Ctrl+Shift+Q"),"window-close",[this]{closePane(currentTerminal());});
    action("copy",QKeySequence("Ctrl+Shift+C"),"edit-copy",[this]{if(auto*t=currentTerminal()){const auto value=t->selectedText(true);if(!value.isEmpty())QApplication::clipboard()->setText(value);}});
    action("paste",QKeySequence("Ctrl+Shift+V"),"edit-paste",[this]{if(auto*t=currentTerminal())t->pasteClipboard();});
    action("selectAll",QKeySequence("Ctrl+Shift+A"),"edit-select-all",[this]{selectAll();});
    action("copyAllHistory",QKeySequence(),"edit-copy",[this]{if(auto*t=currentTerminal()){t->selectAllHistory();QApplication::clipboard()->setText(t->selectedText(true));}});
    action("clear",QKeySequence(),"edit-clear",[this]{if(auto*t=currentTerminal())t->clear();});
    auto *find=action("search",QKeySequence("Ctrl+Shift+F"),"edit-find",[this]{if(auto*t=currentTerminal())t->toggleShowSearchBar();});
    action("splitHorizontal",QKeySequence("Ctrl+Shift+H"),"view-split-left-right",[this]{split(Qt::Horizontal);});
    action("splitVertical",QKeySequence("Ctrl+Shift+J"),"view-split-top-bottom",[this]{split(Qt::Vertical);});
    auto *zin=action("zoomIn",QKeySequence("Ctrl++"),"zoom-in",[this]{zoom(1);});
    zin->setShortcuts({QKeySequence("Ctrl++"),QKeySequence("Ctrl+=")});
    action("zoomOut",QKeySequence("Ctrl+-"),"zoom-out",[this]{zoom(-1);});
    action("normalSize",QKeySequence("Ctrl+0"),"zoom-original",[this]{zoom(0);});
    action("nextTab",QKeySequence("Ctrl+PageDown"),"go-next",[this]{if(tabs->count())tabs->setCurrentIndex((tabs->currentIndex()+1)%tabs->count());});
    action("prevTab",QKeySequence("Ctrl+PageUp"),"go-previous",[this]{if(tabs->count())tabs->setCurrentIndex((tabs->currentIndex()+tabs->count()-1)%tabs->count());});
    auto *prefs=action("preferences",QKeySequence("Ctrl+Shift+P"),"preferences-system",[this]{openPreferences();});
    action("showToolbar",QKeySequence("Ctrl+Shift+M"),"view-toolbar",[this]{toggleToolbar();})->setCheckable(true);
    action("showStatus",QKeySequence(),"view-list-details",[this]{toggleStatus();})->setCheckable(true);
    action("fullscreen",QKeySequence("F11"),"view-fullscreen",[this]{isFullScreen()?showNormal():showFullScreen();})->setCheckable(true);
    action("about",QKeySequence(),"help-about",[this]{about();});
    action("quit",QKeySequence(),"application-exit",[this]{close();});
    // The compact strip is entirely native Qt; no global stylesheet or fixed palette.
    controls=new QWidget(tabs);auto* tools=new QHBoxLayout(controls);tools->setContentsMargins(5,0,5,0);tools->setSpacing(3);
    auto tool=[&](QAction*a,const QString& fallback){auto*b=new QToolButton(controls);b->setAutoRaise(true);b->setDefaultAction(a);
        if(a->icon().isNull()){b->setToolButtonStyle(Qt::ToolButtonTextOnly);b->setText(fallback);}else b->setToolButtonStyle(Qt::ToolButtonIconOnly);
        b->setToolTip(a->text());tools->addWidget(b);return b;};
    tool(newAct,"+");tool(find,trL("search"));tool(prefs,trL("preferences"));
    auto* more=new QToolButton(controls);more->setAutoRaise(true);more->setText("⋮");more->setToolTip(trL("menu"));more->setPopupMode(QToolButton::InstantPopup);
    auto* menu=new QMenu(more);auto* profilesMenu=menu->addMenu(trL("newProfileTab"));
    connect(profilesMenu,&QMenu::aboutToShow,this,[this,profilesMenu]{
        profilesMenu->clear();
        for(const auto& p:settings.profiles.keys())profilesMenu->addAction(profileDisplayName(p),this,[this,p]{newTab(p);});
    });
    for(auto k:{"newTab","closeTab","closePane"})menu->addAction(actions[k]);
    menu->addSeparator();for(auto k:{"splitHorizontal","splitVertical","search","copy","paste","selectAll","copyAllHistory","clear"})menu->addAction(actions[k]);
    menu->addSeparator();for(auto k:{"zoomIn","zoomOut","normalSize","nextTab","prevTab","showToolbar","showStatus","fullscreen"})menu->addAction(actions[k]);
    menu->addSeparator();for(auto k:{"preferences","about","quit"})menu->addAction(actions[k]);
    more->setMenu(menu);tools->addWidget(more);tabs->setCornerWidget(controls,Qt::TopRightCorner);
    // Keep the menu accessible even if toolbar controls are hidden.
    directoryLabel=new QLabel(this);directoryLabel->setTextFormat(Qt::PlainText);directoryLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);directoryLabel->setMinimumWidth(0);
    detailsLabel=new QLabel(this);detailsLabel->setTextFormat(Qt::PlainText);statusBar()->addWidget(directoryLabel,1);statusBar()->addPermanentWidget(detailsLabel);
    statusBar()->setSizeGripEnabled(false);
    resize(800,600);
    if(settings.storage.contains("window/geometry"))restoreGeometry(settings.storage.value("window/geometry").toByteArray());
    else if(QScreen* screen=QGuiApplication::primaryScreen()) move(screen->availableGeometry().center()-rect().center());
    applyAll();
    auto *timer=new QTimer(this);timer->setInterval(700);connect(timer,&QTimer::timeout,this,&MainWindow::updateStatus);timer->start();
}
QAction* MainWindow::action(const char* key,const QKeySequence& seq,const QString& ico,const std::function<void()>& fn) {
    auto*a=new QAction(icon(ico),trL(key),this);a->setObjectName(QString::fromLatin1(key));if(!seq.isEmpty())a->setShortcut(seq);
    a->setShortcutContext(Qt::WindowShortcut);addAction(a);connect(a,&QAction::triggered,this,[fn]{fn();});actions.insert(key,a);return a;
}
void MainWindow::initialSession(){
    newTab(settings.current,options.directory,options.command,options.hold);
    if(auto*t=currentTerminal();t&&!options.geometry.isEmpty()){
        auto match=QRegularExpression("^(\\d+)x(\\d+)(?:[+-]\\d+[+-]\\d+)?$").match(options.geometry);
        if(match.hasMatch()){
            int cols=qBound(20,match.captured(1).toInt(),500),rows=qBound(5,match.captured(2).toInt(),200);
            QFontMetrics fm(t->getTerminalFont());resize(cols*fm.horizontalAdvance('M')+48,rows*fm.height()+78);
        }
    }
    if(options.preferences) QTimer::singleShot(0,this,&MainWindow::openPreferences);
}
QTermWidget* MainWindow::currentTerminal() const {
    QWidget *page=tabs->currentWidget();if(!page)return nullptr;
    if(auto t=activePane.value(page))return t;
    return page->findChild<QTermWidget*>();
}
// Opt-in, only for Bash. A private rc file lives for the pane's lifetime;
// no modification to the user's startup files, and explicit -e commands
// never go through shell integration.
static QStringList promptArgs(QTermWidget* term,const QString& executable,const PromptSettings& p,
                              QProcessEnvironment& env,const QPalette& palette) {
    if(!p.style || QFileInfo(executable).canonicalFilePath().section('/',-1)!="bash")return {};
    QFile source(":/luvarek/bashrc");
    if(!source.open(QIODevice::ReadOnly))return {};
    auto* rc=new QTemporaryFile(QDir::tempPath()+"/luvarek-prompt-XXXXXX",term);
    if(!rc->open()){delete rc;return {};}
    const auto content=source.readAll();
    if(rc->write(content)!=content.size() || !rc->flush()){delete rc;return {};}
    rc->close();
    const auto rgb=[](QColor c){return QString("%1;%2;%3").arg(c.red()).arg(c.green()).arg(c.blue());};
    const auto contrast=[](QColor c,QColor preferred){
        auto linear=[](int v){double n=v/255.;return n<=0.04045?n/12.92:std::pow((n+0.055)/1.055,2.4);};
        auto luminance=[&](QColor color){return 0.2126*linear(color.red())+0.7152*linear(color.green())+0.0722*linear(color.blue());};
        const auto a=luminance(c),b=luminance(preferred);
        if((qMax(a,b)+0.05)/(qMin(a,b)+0.05)>=4.5)return preferred;
        return a>0.179?QColor(Qt::black):QColor(Qt::white);
    };
    QColor primary=palette.color(QPalette::Highlight),secondary=palette.color(QPalette::Button);
    env.insert("LUVAREK_PROMPT_STYLE",p.style==2?"modern":"classic");
    env.insert("LUVAREK_PROMPT_USER",p.user?"1":"0");
    env.insert("LUVAREK_PROMPT_HOST",p.host?"1":"0");
    env.insert("LUVAREK_PROMPT_GIT",p.git?"1":"0");
    env.insert("LUVAREK_PROMPT_BG1",rgb(primary));
    env.insert("LUVAREK_PROMPT_FG1",rgb(contrast(primary,palette.color(QPalette::HighlightedText))));
    env.insert("LUVAREK_PROMPT_BG2",rgb(secondary));
    env.insert("LUVAREK_PROMPT_FG2",rgb(contrast(secondary,palette.color(QPalette::ButtonText))));
    return {"--rcfile",rc->fileName(),"-i"};
}
QTermWidget* MainWindow::makeTerminal(QWidget* page,const QString& profile,const QString& directory,const QStringList& command,bool hold){
    auto* t=new QTermWidget(0);
    // X11 and Wayland both use the user's Qt platform plugin; no native window IDs.
    profileFor.insert(t,settings.profiles.contains(profile)?profile:settings.current);zoomFor.insert(t,0);
    if(!command.isEmpty()) commands.insert(t);
    if(hold)held.insert(t);
    const auto p=settings.profiles.value(profileFor[t]);
    QString executable=command.isEmpty()?shellProgram(p):command.first();
    if(!command.isEmpty() && !executable.contains('/')) {
        auto found=QStandardPaths::findExecutable(executable);if(!found.isEmpty())executable=found;
    }
    programFor[t]=executable;
    t->setShellProgram(executable);t->setArgs(command.isEmpty()?QStringList():command.mid(1));
    t->setWorkingDirectory(validDir(directory));
    auto env=QProcessEnvironment::systemEnvironment();env.insert("TERM","xterm-256color");env.insert("COLORTERM","truecolor");
    env.insert("TERM_PROGRAM","Luvarek-Terminal");env.insert("TERM_PROGRAM_VERSION",LUVAREK_VERSION);
    if(command.isEmpty())t->setArgs(promptArgs(t,executable,settings.prompt,env,palette()));
    t->setEnvironment(env.toStringList());t->setAutoClose(!hold);
    t->setTerminalSizeHint(false);
    applyProfile(t);
    connect(t,&QTermWidget::termGetFocus,this,[this,page,t]{activePane[page]=t;updateTab(t);updateStatus();});
    connect(t,&QTermWidget::titleChanged,this,[this,t]{updateTab(t);updateStatus();});
    connect(t,&QTermWidget::finished,this,[this,t]{
        ended.insert(t);if(!held.contains(t))QTimer::singleShot(0,t,[this,t]{closePane(t,true);});else updateStatus();
    });
    connect(t,&QTermWidget::receivedData,this,[this,t](const QString&){
        if(settings.profiles.value(profileFor.value(t)).scrollOnOutput)t->scrollToEnd();
    });
    connect(t,&QTermWidget::bell,this,[this,t]{
        if(settings.profiles.value(profileFor.value(t)).bell){statusBar()->showMessage(trL("terminalBell"),1200);QApplication::alert(this,800);}
    });
    connect(t,&QTermWidget::urlActivated,this,[](const QUrl& url,bool fromMenu){
        if(!fromMenu && !QApplication::keyboardModifiers().testFlag(Qt::ControlModifier))return;
        if(url.isValid() && (url.scheme()=="https"||url.scheme()=="http"||url.scheme()=="ftp"||url.scheme()=="mailto"))QDesktopServices::openUrl(url);
    });
    connect(t,&QTermWidget::terminalContextMenuRequested,this,[this,t](const QPoint& pos){contextMenu(t,pos);});
    return t;
}
static QImage currentWelcomeImage(const WelcomeSettings& welcome) {
    if(!welcome.enabled || !welcome.image)return {};
    QImage img=readWelcomeImage(welcome.path,welcome.size);
    if(img.isNull())img=readWelcomeImage({},welcome.size);
    return img;
}
void MainWindow::insertWelcome(QTermWidget* t) {
    if(!settings.welcome.enabled)return;
    t->insertWelcome(currentWelcomeImage(settings.welcome),
                     welcomeInformation(settings.welcome,programFor.value(t),t->screen()));
}
bool MainWindow::refreshWelcomes(bool offerNewTab) {
    // No shell input, clear, process restart, or screen/history relocation.
    // Every still-intact welcome is updated; older output is immutable.
    invalidateWelcomeInformationCache();
    const auto& w=settings.welcome;
    const QImage img=currentWelcomeImage(w);
    QPointer<QTermWidget> active=currentTerminal();
    bool activeUpdated=!active, skipped=false;
    for(auto* t:profileFor.keys()) {
        if(ended.contains(t) || commands.contains(t))continue;
        const QStringList info=w.enabled?welcomeInformation(w,programFor.value(t),t->screen()):QStringList();
        const bool updated=t->refreshWelcome(img,info);
        if(t==active)activeUpdated=updated;
        if(!updated)skipped=true;
    }
    const bool visibleWelcome=w.enabled && (!img.isNull() || (w.fields&0x3ff));
    if(offerNewTab && visibleWelcome && active && !activeUpdated) {
        // The requested block may be larger than its original space, may be
        // in history, or the user may be running a full-screen program.
        QMessageBox box(QMessageBox::Question,trL("welcome"),trL("welcomeRefreshNewTab"),
                        QMessageBox::NoButton,this);
        auto* open=box.addButton(trL("newTab"),QMessageBox::AcceptRole);
        box.addButton(trL("cancel"),QMessageBox::RejectRole);
        box.exec();
        if(box.clickedButton()==open && active && profileFor.contains(active))
            newTab(profileFor.value(active),active->workingDirectory());
    } else if(offerNewTab && skipped) {
        statusBar()->showMessage(trL("welcomeRefreshPreserved"),6000);
    }
    return activeUpdated;
}
void MainWindow::newTab(const QString& prof,const QString& dir,const QStringList& cmd,bool hold){
    const QString cwd=dir.isEmpty()?(currentTerminal()?currentTerminal()->workingDirectory():QDir::currentPath()):dir;
    const QString profile=prof.isEmpty()?settings.current:prof;
    auto* page=new QWidget(tabs);auto* layout=new QVBoxLayout(page);layout->setContentsMargins(0,0,0,0);layout->setSpacing(0);
    auto* root=new QSplitter(Qt::Horizontal,page);root->setChildrenCollapsible(false);layout->addWidget(root);
    auto* t=makeTerminal(page,profile,cwd,cmd,hold);root->addWidget(t);activePane[page]=t;
    const int i=tabs->addTab(page,trL("terminal"));tabs->setCurrentIndex(i);
    if(cmd.isEmpty()) insertWelcome(t);
    t->startShellProgram();t->setFocus();updateTab(t);updateStatus();
}
void MainWindow::split(Qt::Orientation orientation){
    auto*t=currentTerminal();if(!t)return;auto* parent=qobject_cast<QSplitter*>(t->parentWidget());if(!parent)return;
    QWidget* page=tabs->currentWidget();auto* next=makeTerminal(page,profileFor.value(t),t->workingDirectory(),{},false);
    if(parent->count()==1 || parent->orientation()==orientation){if(parent->count()==1)parent->setOrientation(orientation);parent->insertWidget(parent->indexOf(t)+1,next);}
    else {
        const int index=parent->indexOf(t);
        auto* sub=new QSplitter(orientation);sub->setChildrenCollapsible(false);parent->replaceWidget(index,sub);
        sub->addWidget(t);sub->addWidget(next);parent=sub;
    }
    QList<int> sizes;for(int i=0;i<parent->count();++i)sizes<<100;parent->setSizes(sizes);
    activePane[page]=next;
    insertWelcome(next);
    next->startShellProgram();next->setFocus();updateTab(next);updateStatus();
}
bool MainWindow::confirm(const QList<QTermWidget*>& terms){
    if(!settings.confirmClose)return true;
    bool busy=false;for(auto*t:terms){int shell=t->getShellPID(),fg=t->getForegroundProcessId();
        if(!ended.contains(t)&&shell>0&&(commands.contains(t)||(fg>0&&fg!=shell))){busy=true;break;}}
    if(!busy)return true;
    QMessageBox box(QMessageBox::Question,trL("closeTab"),trL("running"),QMessageBox::NoButton,this);
    auto* cancel=box.addButton(trL("cancel"),QMessageBox::RejectRole);auto* close=box.addButton(trL("close"),QMessageBox::AcceptRole);
    box.setDefaultButton(cancel);box.exec();return box.clickedButton()==close;
}
void MainWindow::closePane(QTermWidget* t,bool force){
    if(!t||!profileFor.contains(t)||closing)return;
    if(!force&&!confirm({t}))return;
    QWidget*page=nullptr;for(int i=0;i<tabs->count();++i){auto*p=tabs->widget(i);if(p->isAncestorOf(t)){page=p;break;}}
    if(!page)return;
    auto terms=page->findChildren<QTermWidget*>();
    if(terms.size()==1){
        const int index=tabs->indexOf(page);activePane.remove(page);profileFor.remove(t);programFor.remove(t);zoomFor.remove(t);commands.remove(t);ended.remove(t);held.remove(t);
        tabs->removeTab(index);page->deleteLater();if(!tabs->count())close();else updateStatus();return;
    }
    auto* splitter=qobject_cast<QSplitter*>(t->parentWidget());
    profileFor.remove(t);programFor.remove(t);zoomFor.remove(t);commands.remove(t);ended.remove(t);held.remove(t);
    t->hide();t->setParent(nullptr);t->deleteLater();
    if(splitter&&splitter->count()==1){
        if(auto* upper=qobject_cast<QSplitter*>(splitter->parentWidget())){
            QWidget* survivor=splitter->widget(0);survivor->setParent(nullptr);
            upper->replaceWidget(upper->indexOf(splitter),survivor);splitter->deleteLater();
        }
    }
    auto remaining=page->findChildren<QTermWidget*>();
    if(!remaining.isEmpty()){activePane[page]=remaining.first();if(page==tabs->currentWidget())remaining.first()->setFocus();updateTab(remaining.first());}updateStatus();
}
void MainWindow::closeTab(int index){
    auto* page=tabs->widget(index);if(!page)return;
    auto terms=page->findChildren<QTermWidget*>();if(!confirm(terms))return;
    for(auto*t:terms){profileFor.remove(t);programFor.remove(t);zoomFor.remove(t);commands.remove(t);ended.remove(t);held.remove(t);}
    activePane.remove(page);tabs->removeTab(index);page->deleteLater();
    if(!tabs->count())close();else updateStatus();
}
void MainWindow::updateTab(QTermWidget*t){
    if(!t||!profileFor.contains(t))return;
    for(int i=0;i<tabs->count();++i){
        auto*page=tabs->widget(i);if(!page->isAncestorOf(t)||activePane.value(page)!=t)continue;
        auto title=t->title().trimmed();
        if(title.isEmpty()||title=="QTermWidget") title=QFileInfo(t->workingDirectory()).fileName();
        if(title.isEmpty())title=trL("terminal");
        title.replace(QRegularExpression("[\\x00-\\x1f\\x7f]")," ");
        tabs->setTabText(i,title.left(42));tabs->setTabToolTip(i,title.left(250));
        if(page==tabs->currentWidget())setWindowTitle(options.title.isEmpty()?title.left(100)+" — Luvarek Terminal":options.title);
        break;
    }
}
void MainWindow::updateStatus(){
    if(auto*t=currentTerminal()){
        updateTab(t);
        const auto d=t->workingDirectory();
        const QString home=QDir::homePath();
        const QString display=d==home?QStringLiteral("~"):(d.startsWith(home+"/")?QStringLiteral("~")+d.mid(home.size()):d);
        directoryLabel->setText(QFontMetrics(directoryLabel->font()).elidedText(display,Qt::ElideMiddle,qMax(90,width()-245)));
        directoryLabel->setToolTip(d);
        detailsLabel->setText(QString("%1 × %2  ·  UTF-8  ·  %3").arg(t->screenColumnsCount()).arg(t->screenLinesCount()).arg(QFileInfo(programFor.value(t)).fileName()));
    }else{directoryLabel->clear();detailsLabel->clear();}
}
void MainWindow::applyProfile(QTermWidget*t){
    const Profile p=settings.profiles.value(profileFor.value(t),settings.active());
    QFont f=p.font;int sz=f.pointSize()>0?f.pointSize():11;f.setPointSize(qBound(5,sz+zoomFor.value(t),72));t->setTerminalFont(f);
    t->setColorScheme(themeScheme(p,palette()));
    if(t->historySize()!=-1)t->setHistorySize(-1);
    t->setScrollBarPosition(static_cast<QTermWidgetInterface::ScrollBarPosition>(p.scrollbar));
    t->setKeyboardCursorShape(static_cast<QTermWidget::KeyboardCursorShape>(p.cursor));
    t->setBlinkingCursor(p.blink);t->setMargin(p.margin);t->setBoldIntense(p.bold);t->setConfirmMultilinePaste(p.confirmPaste);
}
void MainWindow::applyAll(){
    for(auto*t:profileFor.keys()){if(!settings.profiles.contains(profileFor[t]))profileFor[t]=settings.current;applyProfile(t);}
    statusBar()->setVisible(settings.showStatus);actions["showStatus"]->setChecked(settings.showStatus);
    // Only quick-action buttons disappear; menu remains reachable.
    if(controls){auto buttons=controls->findChildren<QToolButton*>(QString(),Qt::FindDirectChildrenOnly);
        for(auto*b:buttons)if(b->popupMode()!=QToolButton::InstantPopup)b->setVisible(settings.showToolbar);}
    actions["showToolbar"]->setChecked(settings.showToolbar);
}
void MainWindow::openPreferences(){
    const auto before=settings.welcome;
    Preferences dlg(settings,this);if(dlg.exec()==QDialog::Accepted){
        // Existing terminals using the previous default profile retain their own profile unless removed.
        applyAll();updateStatus();
        const auto* pages=dlg.findChild<QTabWidget*>();
        const auto& after=settings.welcome;
        if(before!=after || (pages && pages->currentIndex()==2))
            refreshWelcomes(true);
        if(settings.storage.status()!=QSettings::NoError)QMessageBox::warning(this,trL("preferences"),trL("saveError"));
    }
}
void MainWindow::contextMenu(QTermWidget*t,const QPoint&pos){
    if(!t||!profileFor.contains(t))return;
    t->setFocus();
    auto*page=tabs->currentWidget();if(page)activePane[page]=t;
    QMenu m(this);for(auto key:{"copy","paste","selectAll","copyAllHistory","clear","search"})m.addAction(actions[key]);
    auto links=t->filterActions(t->focusProxy()?t->focusProxy()->mapFromGlobal(t->mapToGlobal(pos)):pos);if(!links.isEmpty()){m.addSeparator();for(auto*a:links)m.addAction(a);}
    m.addSeparator();for(auto key:{"newTab","splitHorizontal","splitVertical","closePane","closeTab","preferences","about"})m.addAction(actions[key]);
    m.exec(t->mapToGlobal(pos));
}
void MainWindow::selectAll(){if(auto*t=currentTerminal())t->selectAllHistory();}
void MainWindow::zoom(int direction){if(auto*t=currentTerminal()){zoomFor[t]=direction==0?0:qBound(-50,zoomFor.value(t)+direction,50);applyProfile(t);updateStatus();}}
void MainWindow::toggleToolbar(){settings.showToolbar=!settings.showToolbar;settings.save();applyAll();}
void MainWindow::toggleStatus(){settings.showStatus=!settings.showStatus;settings.save();applyAll();}
void MainWindow::changeEvent(QEvent*e){
    QMainWindow::changeEvent(e);
    if(e->type()==QEvent::PaletteChange && tabs && !closing && actions.contains("showStatus"))QTimer::singleShot(0,this,[this]{if(!closing){actions["newTab"]->setIcon(icon("tab-new"));actions["search"]->setIcon(icon("edit-find"));actions["preferences"]->setIcon(icon("preferences-system"));applyAll();}});
    if(e->type()==QEvent::WindowStateChange && actions.contains("fullscreen"))actions["fullscreen"]->setChecked(isFullScreen());
}
void MainWindow::saveGeometrySettings(){if(!isFullScreen())settings.storage.setValue("window/geometry",saveGeometry());settings.save();}
void MainWindow::closeEvent(QCloseEvent* e){
    if(closing){e->accept();return;}
    if(!confirm(profileFor.keys())){e->ignore();return;}
    closing=true;saveGeometrySettings();e->accept();
}
void MainWindow::about(){
    QDialog d(this);d.setWindowTitle(trL("about"));d.setWindowIcon(windowIcon());d.setMinimumWidth(465);
    auto*l=new QVBoxLayout(&d);l->setContentsMargins(28,24,28,20);l->setSpacing(10);
    auto*logo=new QLabel(&d);logo->setPixmap(windowIcon().pixmap(84,84));logo->setAlignment(Qt::AlignCenter);l->addWidget(logo);
    auto label=[&](const QString& text,bool strong=false,int size=0){auto*w=new QLabel(text,&d);w->setTextFormat(Qt::PlainText);w->setAlignment(Qt::AlignCenter);w->setWordWrap(true);
        QFont f=w->font();f.setBold(strong);if(size)f.setPointSize(size);w->setFont(f);l->addWidget(w);return w;};
    label("Luvarek Terminal",true,20);label(QString("%1 %2").arg(trL("version"),LUVAREK_VERSION));
    label(trL("aboutDescription"));label("LUVAREK Desktop Environment",true,12);label("Essora Project",true);
    auto* line=new QFrame(&d);line->setFrameShape(QFrame::HLine);line->setFrameShadow(QFrame::Plain);l->addWidget(line);
    const QString engine=QString("%1.%2.%3").arg(QTERMWIDGET_VERSION_MAJOR).arg(QTERMWIDGET_VERSION_MINOR).arg(QTERMWIDGET_VERSION_PATCH);
    label(QString("Qt %1  ·  QTermWidget %2").arg(qVersion(),engine));
    label(trL("platform")+": "+QGuiApplication::platformName()+"  ·  GPL-3.0-only");
    label(trL("tagline"));label("© 2026 Essora Project");
    auto*button=new QPushButton(trL("close"),&d);connect(button,&QPushButton::clicked,&d,&QDialog::accept);
    l->addWidget(button,0,Qt::AlignHCenter);d.exec();
}
void MainWindow::runSelfTest(){
    if(qEnvironmentVariableIsSet("LUVAREK_SHOWCASE_CAPTURE")){
        auto* t=currentTerminal();
        const QString capture=qEnvironmentVariable("LUVAREK_SHOWCASE_CAPTURE");
        const QString mode=qEnvironmentVariable("LUVAREK_SHOWCASE_MODE");
        if(mode=="prompt"){
            t->sendText("ls\ncd projects/luvarek-terminal\ngit status --short --branch\n");
        }else if(mode=="sixel"||mode=="kitty"){
            t->sendText("fastfetch --logo ~/logo.png --logo-type "+mode+
                " --logo-height 11 --pipe false\n");
        }else{closing=true;QCoreApplication::exit(15);return;}
        QTimer::singleShot(4200,this,[this,t,capture,mode]{
            const bool saved=grab().save(capture);
            t->selectAllHistory();const auto output=t->selectedText(true);t->clearSelection();
            bool ok=saved&&output.contains(QChar(0xf015))&&output.contains(QChar(0xe0b0));
            if(mode=="prompt")ok=ok&&output.contains("main");
            else {
                const auto image=t->grab().toImage().convertToFormat(QImage::Format_RGB32);
                int logoPixels=0;
                for(int y=0;y<image.height();++y)for(int x=0;x<qMin(250,image.width());++x){
                    const QColor c(image.pixel(x,y));
                    if(c.green()>125&&c.red()>80&&c.red()<c.green()&&c.blue()<90)++logoPixels;
                }
                ok=ok&&logoPixels>300&&output.contains("Kernel")&&output.contains("Memory");
                qInfo()<<"Showcase logo pixels"<<logoPixels;
            }
            qInfo()<<"Showcase"<<mode<<ok;
            closing=true;QCoreApplication::exit(ok?0:15);
        });
        return;
    }
    if(qEnvironmentVariableIsSet("LUVAREK_FASTFETCH_TEST")){
        auto* t=currentTerminal();
        QString fixture=qEnvironmentVariable("LUVAREK_FASTFETCH_TEST");
        fixture.replace("'","'\"'\"'");
        t->sendText("python3 '"+fixture+"'\n");
        QTimer::singleShot(3300,this,[this,t]{
            const auto image=t->grab().toImage().convertToFormat(QImage::Format_RGB32);
            int hits=0;
            for(int y=0;y<image.height();++y)for(int x=0;x<image.width();++x){
                const QColor c(image.pixel(x,y));
                if(c.red()>190&&c.green()<90&&c.blue()>135)++hits;
            }
            const auto capture=qEnvironmentVariable("LUVAREK_FASTFETCH_CAPTURE");
            if(!capture.isEmpty())grab().save(capture);
            t->selectAllHistory();const QString text=t->selectedText(true);
            const bool ok=hits>40&&text.contains("Fastfetch status: 0");
            qInfo()<<"Fastfetch image pixels"<<hits<<"status"<<ok;
            closing=true;QCoreApplication::exit(ok?0:13);
        });
        return;
    }
    if(qEnvironmentVariableIsSet("LUVAREK_GRAPHICS_TEST")){
        auto* t=currentTerminal();
        auto pixels=[](QTermWidget* term,QColor wanted){
            const auto img=term->grab().toImage().convertToFormat(QImage::Format_RGB32);
            int found=0;
            for(int y=0;y<img.height();++y){
                const auto* row=reinterpret_cast<const QRgb*>(img.constScanLine(y));
                for(int x=0;x<img.width();++x){
                    const QColor c(row[x]);
                    if(qAbs(c.red()-wanted.red())<=5&&qAbs(c.green()-wanted.green())<=5&&qAbs(c.blue()-wanted.blue())<=5)++found;
                }
            }
            return found>40;
        };
        QString path=qEnvironmentVariable("LUVAREK_GRAPHICS_TEST");
        path.replace("'","'\"'\"'");
        t->sendText("python3 '"+path+"'\n");
        QTimer::singleShot(2400,this,[this,t,pixels]{
            const bool sixel=pixels(t,QColor(255,0,173));
            const bool kitty=pixels(t,QColor(0,222,255));
            const bool compressed=pixels(t,QColor(251,193,17));
            t->selectAllHistory();const auto text=t->selectedText(true);
            const bool replies=text.contains("GRAPHICS_QUERY_OK")&&text.contains("FILE_TRANSFER_REJECTED");
            const bool clean=!text.contains("GRAPHICS_LEAK_MARKER")&&text.contains("AFTER_GRAPHICS");
            t->clearSelection();
            const auto* startBar=t->findChild<QScrollBar*>();
            const int scrollStart=startBar?startBar->value():0;
            const auto capture=qEnvironmentVariable("LUVAREK_GRAPHICS_CAPTURE");
            if(!capture.isEmpty()){QCoreApplication::processEvents();grab().save(capture);}
            t->sendText("yes GRAPHICS_SCROLL | head -n 140\n");
            QTimer::singleShot(650,this,[this,t,pixels,sixel,kitty,compressed,replies,clean,scrollStart]{
                const bool scrolled=!pixels(t,QColor(255,0,173));
                auto* bar=t->findChild<QScrollBar*>();if(bar)bar->setValue(scrollStart);
                QTimer::singleShot(250,this,[this,t,pixels,sixel,kitty,compressed,replies,clean,scrolled]{
                    bool restored=pixels(t,QColor(255,0,173))&&pixels(t,QColor(0,222,255));
                    const bool ok=sixel&&kitty&&compressed&&replies&&clean&&scrolled&&restored;
                    qInfo()<<"Graphics: SIXEL"<<sixel<<"Kitty PNG"<<kitty<<"zlib RGB"<<compressed
                           <<"queries/file rejection"<<replies<<"clean stream"<<clean<<"scroll out"<<scrolled<<"scroll back"<<restored;
                    closing=true;QCoreApplication::exit(ok?0:11);
                });
            });
        });
        return;
    }
    if(qEnvironmentVariableIsSet("LUVAREK_PROMPT_TEST")){
        auto* t=currentTerminal();
        const auto capture=qEnvironmentVariable("LUVAREK_PROMPT_CAPTURE");
        const QImage preview=t->grab().toImage().convertToFormat(QImage::Format_RGB32);
        const QColor accent=palette().color(QPalette::Highlight);
        int accentPixels=0;
        for(int y=0;y<preview.height();++y)for(int x=0;x<preview.width();++x)
            if(preview.pixel(x,y)==accent.rgb())++accentPixels;
        if(!capture.isEmpty())grab().save(capture);
        t->selectAllHistory();const auto first=t->selectedText(true);t->clearSelection();
        const bool modern=first.contains(QChar(0xe0b0))&&first.contains(QChar(0xf015));
        const bool startup=first.contains("USER_RC_RAN");
        const auto expected=qEnvironmentVariable("LUVAREK_PROMPT_TEST");
        const bool style=expected=="modern"?(modern&&accentPixels>100):!modern;
        qInfo()<<"Prompt accent pixels:"<<accentPixels;
        t->sendText("printf 'PROMPT_COMMAND_OK\\n'\n");
        QTimer::singleShot(300,this,[this,t,style,startup,expected]{
            t->selectAllHistory();const auto output=t->selectedText(true);
            const bool command=output.contains("PROMPT_COMMAND_OK");
            const bool hook=output.count("USER_PROMPT_HOOK")>=2;
            const bool preserved=expected!="system"||output.contains("MY_OWN_PROMPT");
            qInfo()<<"Prompt: style"<<style<<"user startup"<<startup<<"command"<<command<<"existing hook"<<hook<<"preserved"<<preserved;
            closing=true;QCoreApplication::exit(style&&startup&&command&&hook&&preserved?0:12);
        });
        return;
    }
    if(qEnvironmentVariableIsSet("LUVAREK_I18N_TEST")){
        auto*term=currentTerminal();
        const auto* label=term?term->findChild<QLabel*>("findLabel"):nullptr;
        QtDialogTranslator fallback;
        Preferences preferences(settings,this);
        const auto* prefTabs=preferences.findChild<QTabWidget*>();
        const auto* ageField=preferences.findChild<QCheckBox*>("welcomeField9");
        WelcomeSettings ageOnly;ageOnly.fields=512;
        const auto ageLine=welcomeInformation(ageOnly,QString(),screen()).value(0);
        QJsonObject audit{{"locale",QLocale::system().name()},
            {"copy",actions["copy"]->text()},{"profile",profileDisplayName("Default")},
            {"search",label?label->text():QString()},
            {"qtCancel",fallback.translate("QPlatformTheme","Cancel")},
            {"about",actions["about"]->text()},
            {"welcome",prefTabs?prefTabs->tabText(2):QString()},
            {"welcomeAge",ageField?ageField->text():QString()},
            {"welcomeAgeLine",ageLine},
            {"prompt",prefTabs?prefTabs->tabText(3):QString()},
            {"promptStyle",preferences.findChild<QComboBox*>("promptStyle")->itemText(2)}};
        qInfo().noquote()<<"LUVAREK_I18N"<<QString::fromUtf8(QJsonDocument(audit).toJson(QJsonDocument::Compact));
        closing=true;QCoreApplication::exit(label?0:7);return;
    }
    if(qEnvironmentVariable("LUVAREK_WELCOME_TEST")=="refresh"){
        auto* t=currentTerminal();
        const int pid=t->getShellPID();
        auto pixelCount=[](QTermWidget* term, QRgb color){
            auto image=term->grab().toImage().convertToFormat(QImage::Format_RGB32);
            int hits=0;
            for(int y=0;y<image.height();++y) {
                const auto* row=reinterpret_cast<const QRgb*>(image.constScanLine(y));
                for(int x=0;x<image.width();++x) if(row[x]==color)++hits;
            }
            return hits;
        };
        auto selected=[t](){t->selectAllHistory();return t->selectedText(true);};
        auto save=[this](std::function<void(QDialog*)> edit){
            QTimer::singleShot(0,this,[edit]{
                auto* d=qobject_cast<QDialog*>(QApplication::activeModalWidget());
                if(!d)return;
                d->findChild<QTabWidget*>()->setCurrentIndex(2);
                edit(d);d->accept();
            });
            openPreferences();
            QCoreApplication::processEvents();
        };
        const QRgb oldColor=qRgb(255,0,173),newColor=qRgb(0,214,255);
        t->sendText("printf 'LIVE_%s_MARKER\\n' OUTPUT\n");
        QTimer::singleShot(350,this,[this,t,pid,pixelCount,selected,save,oldColor,newColor]{
            const bool original=pixelCount(t,oldColor)>16 && selected().contains("LIVE_OUTPUT_MARKER");
            save([](QDialog* d){d->findChild<QLineEdit*>("welcomePath")->setText(qEnvironmentVariable("LUVAREK_WELCOME_NEXT_IMAGE"));});
            const int originalSize=pixelCount(t,newColor);
            const bool image=originalSize>16 && pixelCount(t,oldColor)==0;
            save([](QDialog* d){
                d->findChild<QSpinBox*>("welcomeSize")->setValue(96);
                for(int i=0;i<10;++i)d->findChild<QCheckBox*>(QStringLiteral("welcomeField%1").arg(i))->setChecked(i==3||i==8);
            });
            const QString changed=selected();
            const bool fields=changed.contains(trL("welcomeKernel")+":") &&
                  changed.contains(trL("welcomeMemory")+":") && !changed.contains(trL("welcomeHost")+":");
            const int smaller=pixelCount(t,newColor);
            const bool size=smaller>16 && smaller<originalSize;
            save([](QDialog* d){d->findChild<QCheckBox*>("welcomeEnabled")->setChecked(false);});
            const bool disabled=pixelCount(t,newColor)==0 && !selected().contains(trL("welcomeKernel")+":");
            save([](QDialog* d){d->findChild<QCheckBox*>("welcomeEnabled")->setChecked(true);});
            const bool restored=pixelCount(t,newColor)>16 && selected().contains(trL("welcomeKernel")+":");
            QStringList excessive;
            for(int i=0;i<100;++i)excessive<<"too large";
            const bool oversized=!t->refreshWelcome({},excessive) && selected().contains("LIVE_OUTPUT_MARKER");
            const bool sameShell=pid>0 && t->getShellPID()==pid && tabs->count()==1;
            t->sendText("yes LIVE_SCROLL_MARKER | head -n 100\n");
            QTimer::singleShot(700,this,[this,t,pid,selected,save,original,image,fields,size,disabled,restored,oversized,sameShell]{
                const QString before=selected();
                const bool rejected=!refreshWelcomes(false);
                const bool preserved=before==selected() && before.contains("LIVE_SCROLL_MARKER") &&
                    before.contains("LIVE_OUTPUT_MARKER") && t->getShellPID()==pid;
                qInfo()<<"Live welcome:"<<original<<"image:"<<image<<"size:"<<size<<"fields:"<<fields
                    <<"disable:"<<disabled<<"restore:"<<restored<<"oversized rejected:"<<oversized
                    <<"same shell:"<<sameShell<<"scrolled rejected:"<<rejected<<"history preserved:"<<preserved;
                const bool all=original&&image&&fields&&size&&disabled&&restored&&oversized&&sameShell&&rejected&&preserved;
                // Real fallback dialog: open a new tab without terminating the old one.
                bool offered=false;
                QTimer watcher;
                connect(&watcher,&QTimer::timeout,this,[&]{
                    if(auto* box=qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))
                        for(auto* button:box->buttons())if(button->text()==trL("newTab")){
                            offered=true;watcher.stop();button->click();break;
                        }
                });
                watcher.start(20);
                save([](QDialog*){});
                watcher.stop();
                auto* next=currentTerminal();
                const bool newPane=offered && next && next!=t && tabs->count()==2 &&
                    t->getShellPID()==pid && before==selected();
                if(next)next->selectAllHistory();
                const bool newInfo=next && next->selectedText(true).contains(trL("welcomeKernel")+":");
                qInfo()<<"Fallback offered:"<<offered<<"new tab:"<<newPane<<"new welcome:"<<newInfo;
                closing=true;QCoreApplication::exit(all&&newPane&&newInfo?0:10);
            });
        });
        return;
    }
    if(qEnvironmentVariableIsSet("LUVAREK_WELCOME_TEST")){
        auto* t=currentTerminal();
        const bool expected=settings.welcome.enabled;
        const bool customImage=expected&&settings.welcome.image&&!settings.welcome.path.isEmpty();
        auto hasColor=[](QTermWidget* term){
            const QImage pic=term->grab().toImage().convertToFormat(QImage::Format_RGB32);
            int hits=0;
            for(int y=0;y<pic.height();++y) {
                const auto* pixels=reinterpret_cast<const QRgb*>(pic.constScanLine(y));
                for(int x=0;x<pic.width();++x) if(pixels[x]==qRgb(255,0,173)) ++hits;
            }
            return hits>16;
        };
        t->selectAllHistory();
        const auto text=t->selectedText(true);
        bool info=true;
        for(unsigned i=0;i<10;++i) {
            bool wanted=expected&&(settings.welcome.fields&(1u<<i));
            // Exact labels with a colon are distinct from the default shell prompt.
            if(text.contains(trL(welcomeFields[i])+":")!=wanted)info=false;
        }
        const bool image=(hasColor(t)==customImage);
        auto* bar=t->findChild<QScrollBar*>();
        t->sendText("yes WELCOME_SCROLL_TEST | head -n 100\n");
        QTimer::singleShot(700,this,[this,t,bar,info,image,customImage,expected,hasColor]{
            bool scrolled=!hasColor(t)&&t->historyLinesCount()>0;
            if(bar)bar->setValue(0);
            QTimer::singleShot(150,this,[this,t,info,image,customImage,expected,scrolled,hasColor]{
                const bool restored=hasColor(t)==customImage;
                t->selectAllHistory();
                const bool history=t->selectedText(true).contains("WELCOME_SCROLL_TEST");
                newTab();split(Qt::Horizontal);
                auto* pane=currentTerminal();
                QTimer::singleShot(250,this,[this,pane,info,image,restored,scrolled,history,customImage,expected,hasColor]{
                    pane->selectAllHistory();
                    const bool splitInfo=pane->selectedText(true).contains(trL("welcomeKernel")+":") ==
                        (expected&&bool(settings.welcome.fields&8));
                    const bool splitImage=hasColor(pane)==customImage;
                    qInfo()<<"Welcome info:"<<info<<"image:"<<image<<"scroll out:"<<scrolled
                           <<"scroll back:"<<restored<<"history:"<<history<<"split info:"<<splitInfo<<"split image:"<<splitImage;
                    closing=true;QCoreApplication::exit(info&&image&&scrolled&&restored&&history&&splitInfo&&splitImage?0:9);
                });
            });
        });
        return;
    }
    const QString screenshotPath=qEnvironmentVariable("LUVAREK_TEST_CAPTURE");
    if(!screenshotPath.isEmpty()){
        // Actual application and PTYs, with an isolated demo profile.
        Profile& demo=settings.profiles[settings.current];
        demo.scheme="custom";demo.background=QColor("#1b202c");demo.foreground=QColor("#e6e9e5");
        demo.blink=false;demo.font.setPointSize(12);
        applyAll();
        resize(1250,654);
        options.title="Luvarek Terminal";
        newTab(settings.current,options.directory);
        auto* left=currentTerminal();
        split(Qt::Horizontal);
        QTimer::singleShot(400,this,[this,left,screenshotPath]{
            QTimer::singleShot(800,this,[this,left,screenshotPath]{
                if(left)left->setFocus();
                updateStatus();
                QCoreApplication::processEvents();
                const bool terminalOk=grab().save(screenshotPath+"/terminal.png");
                auto aboutOk=std::make_shared<bool>(false);
                QTimer::singleShot(250,this,[this,screenshotPath,aboutOk]{
                    auto* modal=qobject_cast<QDialog*>(QApplication::activeModalWidget());
                    if(!modal)return;
                    QPixmap combined=grab();
                    const QPixmap dialog=modal->grab();
                    // Combine the actual dialog and main window as rendered by Qt offscreen.
                    QPainter painter(&combined);
                    const QPoint pos((combined.width()-dialog.width())/2,(combined.height()-dialog.height())/2);
                    painter.drawPixmap(pos,dialog);
                    painter.end();
                    *aboutOk=combined.save(screenshotPath+"/terminal-about.png");
                    modal->reject();
                });
                about();
                Preferences pref(settings,this);
                auto* prefTabs=pref.findChild<QTabWidget*>();
                if(prefTabs)prefTabs->setCurrentIndex(2);
                pref.show();
                QCoreApplication::processEvents();
                QPixmap welcomeCapture=grab();
                const QPixmap welcomeDialog=pref.grab();
                QPainter welcomePainter(&welcomeCapture);
                const QPoint welcomePos(qMax(0,welcomeCapture.width()-welcomeDialog.width()-16),
                    qMax(0,(welcomeCapture.height()-welcomeDialog.height())/2));
                welcomePainter.drawPixmap(welcomePos,welcomeDialog);
                welcomePainter.end();
                const bool prefOk=welcomeCapture.save(screenshotPath+"/welcome-preferences.png");
                pref.hide();
                closing=true;QCoreApplication::exit(terminalOk&&*aboutOk&&prefOk?0:8);
            });
        });
        return;
    }
    bool countOk=false;
    const int count=qEnvironmentVariableIntValue("LUVAREK_HISTORY_TEST_LINES",&countOk);
    if(countOk&&count>0){
        auto*t=currentTerminal();
        if(!t||t->historySize()!=-1){qWarning()<<"Unlimited history not enabled";QCoreApplication::exit(5);return;}
        // Verify that the right mouse button opens the pane's real menu.
        auto menuSeen=std::make_shared<bool>(false);
        auto*w=t->focusProxy();
        QTimer::singleShot(60,this,[this,menuSeen]{
            if(auto*m=qobject_cast<QMenu*>(QApplication::activePopupWidget())){
                *menuSeen=m->actions().contains(actions["selectAll"])&&m->actions().contains(actions["copyAllHistory"]);
                m->close();
            }
        });
        if(w){
            const QPointF pos(30,30);
            QMouseEvent right(QEvent::MouseButtonPress,pos,w->mapToGlobal(pos.toPoint()),
                              Qt::RightButton,Qt::RightButton,Qt::NoModifier);
            QApplication::sendEvent(w,&right);
        }
        const bool menuOk=*menuSeen;
        // The shell command itself does not contain either complete marker.
        auto received=std::make_shared<QString>();
        auto done=std::make_shared<bool>(false);
        const QString first="LUVAREK_FIRST_MARKER",last="LUVAREK_LAST_MARKER";
        connect(t,&QTermWidget::receivedData,this,[this,t,count,first,last,received,done,menuOk](const QString& data){
            if(*done)return;
            *received=received->right(64)+data;
            if(!received->contains(last))return;
            *done=true;
            QTimer::singleShot(250,this,[this,t,count,first,last,menuOk]{
                actions["selectAll"]->trigger();
                actions["copy"]->trigger();
                const QString copied=QApplication::clipboard()->text();
                const int a=copied.indexOf(first+"\n");
                const int b=copied.indexOf(last,a+first.size()+1);
                // Some initial grid rows already contain trailing blank cells;
                // retain those in clipboard text, but verify every payload line.
                int payloadLines=0;
                bool every=a>=0&&b>=0;
                if(every){
                    qsizetype i=a+first.size()+1;
                    while(i<b){
                        if(copied.at(i++)!=QLatin1Char('L')){every=false;break;}
                        while(i<b&&copied.at(i)==QLatin1Char(' '))++i;
                        if(i>=b||copied.at(i++)!=QLatin1Char('\n')){every=false;break;}
                        ++payloadLines;
                    }
                    every=every&&payloadLines==count;
                }
                if(!every)qWarning()<<"Unable to verify complete payload, lines:" << payloadLines;
                actions["copyAllHistory"]->trigger();
                const bool direct=QApplication::clipboard()->text()==copied;
                const bool retained=t->historyLinesCount()>=count-t->screenLinesCount();
                qInfo()<<"Context menu:" << menuOk <<"unlimited:" << (t->historySize()==-1)
                       <<"lines on disk:" << t->historyLinesCount() <<"expected payload lines:" << count
                       <<"complete copy:" << every <<"direct copy:" << direct;
                closing=true;QCoreApplication::exit(menuOk&&every&&direct&&retained?0:6);
            });
        });
        t->sendText(QString("printf 'LUVAREK_%s_MARKER\\n' FIRST; yes L | head -n %1; printf 'LUVAREK_%s_MARKER\\n' LAST\n").arg(count));
        return;
    }
    // Exercise a real PTY, with isolated XDG config supplied by tests/smoke.sh.
    auto seen=std::make_shared<bool>(false);auto*t=currentTerminal();if(!t){QCoreApplication::exit(2);return;}
    connect(t,&QTermWidget::receivedData,this,[seen](const QString& data){if(data.contains("LUVAREK_PTY_OK"))*seen=true;});
    t->sendText("printf 'LUVAREK_%s_OK\\n' PTY\n");
    QTimer::singleShot(1400,this,[this,seen]{
        const bool ok=*seen;
        const bool layouts=QTermWidget::availableKeyBindings().contains("default");
        const bool schemes=QTermWidget::availableColorSchemes().contains("WhiteOnBlack");
        newTab();split(Qt::Horizontal);split(Qt::Vertical);
        const bool layout=tabs->count()==2 && tabs->currentWidget()->findChildren<QTermWidget*>().size()==3;
        closePane(currentTerminal(),true);
        const bool closeOk=tabs->currentWidget()->findChildren<QTermWidget*>().size()==2;
        qInfo()<<"PTY output:" << ok <<"tabs/split:" << layout <<"close pane:" << closeOk
               <<"key layouts:" << layouts <<"color schemes:" << schemes;
        closing=true;QCoreApplication::exit(ok&&layout&&closeOk&&layouts&&schemes?0:3);
    });
}
