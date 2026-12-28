// Copyright (C) 2026 Essora Project
// SPDX-License-Identifier: GPL-3.0-only
#include "sessiontheme.h"
#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QIcon>
#include <QLibraryInfo>
#include <QProcess>
#include <QProcessEnvironment>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>
#include <QStyle>
#include <QStyleFactory>
#include <QWidget>
#include <QHash>
#include <QSet>
#include <array>
#include <cstdio>
#include <grp.h>
#include <limits>
#include <pwd.h>
#include <sys/stat.h>
#include <sys/prctl.h>
#include <unistd.h>
#include <vector>

namespace SessionTheme {
namespace {
constexpr QPalette::ColorRole roles[]={
    QPalette::Window,QPalette::WindowText,QPalette::Base,QPalette::AlternateBase,
    QPalette::Text,QPalette::Button,QPalette::ButtonText,QPalette::BrightText,
    QPalette::Highlight,QPalette::HighlightedText,QPalette::ToolTipBase,QPalette::ToolTipText,
    QPalette::Link,QPalette::LinkVisited,QPalette::PlaceholderText,QPalette::Light,
    QPalette::Midlight,QPalette::Dark,QPalette::Mid,QPalette::Shadow
};
constexpr QPalette::ColorGroup groups[]={QPalette::Active,QPalette::Inactive,QPalette::Disabled};
constexpr int colorCount=int(std::size(roles)*std::size(groups));
bool safeName(const QString& name) {
    static const QRegularExpression re(QStringLiteral("^[A-Za-z0-9_.+ -]{1,96}$"));
    return re.match(name).hasMatch() && name==name.trimmed() && name!="." && name!="..";
}
bool luvarekStyle(const QString& name) {
    const auto key=name.toLower();
    return key=="luvarek" || key.startsWith("luvarek-");
}
bool nativeDesktop() {
    const auto d=(qEnvironmentVariable("XDG_CURRENT_DESKTOP")+":"+qEnvironmentVariable("XDG_SESSION_DESKTOP")+":"+qEnvironmentVariable("DESKTOP_SESSION")).toLower();
    return d.contains("luvarek")||d.contains("sonic")||d.contains("plasma")||d.contains("kde")||d.contains("lxqt")||d.contains("fluxbox2-qt");
}
bool luvarekDesktop() {
    return (qEnvironmentVariable("XDG_CURRENT_DESKTOP")+":"+qEnvironmentVariable("XDG_SESSION_DESKTOP")+":"+qEnvironmentVariable("DESKTOP_SESSION")).contains("luvarek",Qt::CaseInsensitive);
}
bool installedPlatformTheme(const QString& file) {
    QStringList roots{QLibraryInfo::path(QLibraryInfo::PluginsPath)};
    roots+=qEnvironmentVariable("QT_PLUGIN_PATH").split(':',Qt::SkipEmptyParts);
    for(const auto& root:roots) if(QFileInfo::exists(root+"/platformthemes/"+file))return true;
    return false;
}
void prepareNativeEnvironment() {
    // Respect the desktop's chosen Qt style/platform theme. In lightweight
    // desktops only, prefer a configured Qt6ct over the optional GTK3 bridge.
    if(!qEnvironmentVariableIsEmpty("QT_QPA_PLATFORMTHEME") || nativeDesktop() ||
       !qEnvironmentVariableIsEmpty("QT_STYLE_OVERRIDE"))return;
    const QString config=QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    if(QFileInfo::exists(config+"/qt6ct/qt6ct.conf") && installedPlatformTheme("libqt6ct.so"))
        qputenv("QT_QPA_PLATFORMTHEME","qt6ct");
    else if(installedPlatformTheme("libqgtk3.so"))
        qputenv("QT_QPA_PLATFORMTHEME","gtk3");
}
bool trustedRootPath(const QString& path) {
    // Test both the canonical object and its ancestors. A writable parent
    // could otherwise replace a supposedly trusted plugin or icon directory.
    if(!QDir::isAbsolutePath(path))return false;
    QString p=QFileInfo(path).canonicalFilePath();
    if(p.isEmpty())return false;
    for(;;) {
        struct stat st{};
        if(::stat(QFile::encodeName(p).constData(),&st)!=0 || st.st_uid!=0 ||
           (st.st_mode&(S_IWGRP|S_IWOTH)))return false;
        if(p=="/")return true;
        p=QFileInfo(p).absolutePath();
    }
}
QStringList trustedPaths(const QStringList& paths) {
    QStringList result;
    for(const auto& path:paths)if(trustedRootPath(path))result<<QFileInfo(path).canonicalFilePath();
    result.removeDuplicates();return result;
}
bool systemIconInstalled(const QString& name) {
    if(!safeName(name) || name=="hicolor")return false;
    const QStringList roots{QStringLiteral("/usr/share/icons"),QStringLiteral("/usr/local/share/icons"),
                            QStringLiteral("/opt/essora/sonicde/share/icons")};
    for(const auto& root:roots)if(trustedRootPath(root+"/"+name+"/index.theme"))return true;
    return false;
}
void nativeStyle(QApplication& app) {
    if(!luvarekDesktop() || !app.style() || luvarekStyle(app.style()->objectName()) ||
       !qEnvironmentVariableIsEmpty("QT_STYLE_OVERRIDE") ||
       !qEnvironmentVariableIsEmpty("QT_QPA_PLATFORMTHEME"))return;
    for(const auto& key:QStyleFactory::keys())if(luvarekStyle(key)) {
        if(auto* style=QStyleFactory::create(key)){app.setStyle(style);return;}
    }
}
void nativeIcons() {
    // Qt normally exposes the platform icon theme; support Luvarek's profile
    // and Qt6ct only if the platform returned the generic hicolor fallback.
    if(safeName(QIcon::themeName()) && QIcon::themeName()!="hicolor")return;
    const QString config=QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    QString name;
    if(luvarekDesktop())name=QSettings(config+"/luvarek/desktop.conf",QSettings::IniFormat).value("Appearance/IconTheme").toString();
    if(!safeName(name)||name=="hicolor")name=QSettings(config+"/qt6ct/qt6ct.conf",QSettings::IniFormat).value("Appearance/icon_theme").toString();
    if(!safeName(name)||name=="hicolor")name=QSettings(config+"/kdeglobals",QSettings::IniFormat).value("Icons/Theme").toString();
    if(!safeName(name)||name=="hicolor")name=QSettings(config+"/gtk-3.0/settings.ini",QSettings::IniFormat).value("Settings/gtk-icon-theme-name").toString();
    if(safeName(name) && name!="hicolor")QIcon::setThemeName(name);
}
struct DesktopUser {
    uid_t uid=0; gid_t gid=0; QString name,home;
    explicit operator bool() const { return uid!=0&&!home.isEmpty(); }
};
DesktopUser userById(uid_t uid) {
    if(uid==0 || uid==std::numeric_limits<uid_t>::max())return {};
    const auto* pw=::getpwuid(uid);
    if(!pw || !pw->pw_name || !pw->pw_dir)return {};
    const auto home=QString::fromLocal8Bit(pw->pw_dir);
    if(!QDir::isAbsolutePath(home)||home=="/")return {};
    return {uid,pw->pw_gid,QString::fromLocal8Bit(pw->pw_name),home};
}
DesktopUser userByNumber(const QByteArray& text) {
    if(text.isEmpty()||text.size()>10)return {};
    for(char c:text)if(c<'0'||c>'9')return {};
    bool ok=false;const auto n=text.toULongLong(&ok);
    return ok&&n<std::numeric_limits<uid_t>::max()?userById(uid_t(n)):DesktopUser{};
}
DesktopUser userByName(const QByteArray& name) {
    if(name.isEmpty()||name.size()>128||name.contains('/')||name.contains('\0'))return {};
    const auto* pw=::getpwnam(name.constData());
    return pw?userById(pw->pw_uid):DesktopUser{};
}
QByteArray readSmall(const QString& path, qsizetype limit) {
    QFile file(path);
    if(!file.open(QIODevice::ReadOnly))return {};
    const auto bytes=file.read(limit+1);
    return bytes.size()<=limit?bytes:QByteArray{};
}
struct Parent { qint64 pid; uid_t uid; };
QList<Parent> parents() {
    QList<Parent> result;
    qint64 pid=::getppid();
    for(int i=0;i<24 && pid>1;++i) {
        const auto text=readSmall(QString("/proc/%1/status").arg(pid),65536);
        qint64 next=0;uid_t uid=0;
        for(const auto& line:text.split('\n')) {
            if(line.startsWith("PPid:"))next=line.mid(5).simplified().toLongLong();
            else if(line.startsWith("Uid:"))uid=uid_t(line.mid(4).simplified().split(' ').value(0).toUInt());
        }
        if(text.isEmpty()||next==pid)break;
        result.append({pid,uid});
        pid=next;
    }
    return result;
}
DesktopUser identifyUser(const QList<Parent>& chain) {
    for(const char* key:{"SUDO_UID","PKEXEC_UID"})if(auto user=userByNumber(qgetenv(key));user)return user;
    for(const char* key:{"SUDO_USER","DOAS_USER"})if(auto user=userByName(qgetenv(key));user)return user;
    for(const auto& p:chain)if(auto user=userById(p.uid);user)return user;
    // loginuid is useful with su/gksu and independent of any init system.
    if(auto user=userByNumber(readSmall("/proc/self/loginuid",32).trimmed());user)return user;
    const QString runtime=qEnvironmentVariable("XDG_RUNTIME_DIR");
    if(QDir::isAbsolutePath(runtime)&&QFileInfo(runtime).isDir())
        if(auto user=userById(QFileInfo(runtime).ownerId());user)return user;
    const QString home=qEnvironmentVariable("HOME");
    if(QDir::isAbsolutePath(home)&&QFileInfo(home).isDir())
        if(auto user=userById(QFileInfo(home).ownerId());user && QFileInfo(user.home)==QFileInfo(home))return user;
    const QString auth=qEnvironmentVariable("XAUTHORITY");
    if(QDir::isAbsolutePath(auth)&&QFileInfo(auth).isFile())
        if(auto user=userById(QFileInfo(auth).ownerId());user)return user;
    return {};
}
QStringList sharedVariables() {
    // Only session-display and cosmetic variables, never a root PATH, SSH
    // agent, loader variables, arbitrary commands, or root credentials.
    return {"DISPLAY","WAYLAND_DISPLAY","XAUTHORITY","DBUS_SESSION_BUS_ADDRESS",
        "XDG_CURRENT_DESKTOP","XDG_SESSION_DESKTOP","DESKTOP_SESSION","XDG_SESSION_TYPE",
        "QT_QPA_PLATFORM","QT_QPA_PLATFORMTHEME","QT_STYLE_OVERRIDE","QT_PLUGIN_PATH",
        "QT_QPA_PLATFORM_PLUGIN_PATH","QT_SCALE_FACTOR","QT_FONT_DPI","QT_SCREEN_SCALE_FACTORS",
        "QT_AUTO_SCREEN_SCALE_FACTOR","GTK_THEME","GDK_SCALE","GDK_DPI_SCALE","LANG","LC_ALL","LC_CTYPE"};
}
QHash<QString,QString> processVariables(const QString& pid,const QStringList& allowed) {
    QHash<QString,QString> result;
    for(const auto& pair:readSmall("/proc/"+pid+"/environ",262144).split('\0')) {
        const auto e=pair.indexOf('=');
        if(e<=0)continue;
        const auto key=QString::fromLatin1(pair.left(e));
        if(allowed.contains(key))result.insert(key,QString::fromLocal8Bit(pair.mid(e+1)));
    }
    return result;
}
bool sameDisplay(const QHash<QString,QString>& candidate,const QProcessEnvironment& current) {
    const auto wayland=current.value("WAYLAND_DISPLAY"),display=current.value("DISPLAY");
    if(!wayland.isEmpty()) {
        if(candidate.value("WAYLAND_DISPLAY")!=wayland)return false;
        const auto runtime=current.value("XDG_RUNTIME_DIR");
        return runtime.isEmpty()||candidate.value("XDG_RUNTIME_DIR")==runtime;
    }
    return !display.isEmpty() && candidate.value("DISPLAY")==display;
}
QHash<QString,QString> graphicalSession(const DesktopUser& user,const QProcessEnvironment& current,
                                         const QStringList& allowed) {
    // Bounded lookup, only the already identified account and matching display.
    // A login on another X11/Wayland display must not influence this launch.
    QHash<QString,QString> best;int bestScore=0,checked=0;
    const auto pids=QDir("/proc").entryList(QDir::Dirs|QDir::NoDotAndDotDot,QDir::Name);
    for(const auto& pid:pids) {
        bool ok=false;pid.toLongLong(&ok);
        if(!ok||QFileInfo("/proc/"+pid).ownerId()!=user.uid)continue;
        if(++checked>384)break;
        const auto values=processVariables(pid,allowed);
        if(!sameDisplay(values,current))continue;
        int score=0;
        for(const auto& key:{"XDG_CURRENT_DESKTOP","XDG_SESSION_DESKTOP","DESKTOP_SESSION",
                             "QT_QPA_PLATFORMTHEME","QT_STYLE_OVERRIDE","QT_PLUGIN_PATH",
                             "XDG_CONFIG_HOME","XDG_RUNTIME_DIR","XAUTHORITY"})
            if(!values.value(key).isEmpty())++score;
        if(score>bestScore){best=values;bestScore=score;}
        if(score>=8)break;
    }
    return best;
}
QProcessEnvironment probeEnvironment(const DesktopUser& user,const QList<Parent>& chain) {
    QProcessEnvironment env;
    const auto keys=sharedVariables();
    for(const auto& key:keys)if(qEnvironmentVariableIsSet(key.toLatin1().constData()))
        env.insert(key,qEnvironmentVariable(key.toLatin1().constData()));
    // The nearest parent in the invoking account supplies the graphical
    // session variables. Further ancestors fill missing values.
    QStringList allowed=keys;
    allowed<<"XDG_CONFIG_HOME"<<"XDG_DATA_HOME"<<"XDG_CACHE_HOME"<<"XDG_STATE_HOME"
           <<"XDG_CONFIG_DIRS"<<"XDG_DATA_DIRS"<<"XDG_RUNTIME_DIR"<<"FONTCONFIG_FILE"<<"FONTCONFIG_PATH";
    QSet<QString> recovered;
    for(const auto& p:chain)if(p.uid==user.uid) {
        const auto values=processVariables(QString::number(p.pid),allowed);
        for(auto it=values.cbegin();it!=values.cend();++it)if(!recovered.contains(it.key())) {
            env.insert(it.key(),it.value());recovered.insert(it.key());
        }
    }
    if(!recovered.contains("QT_STYLE_OVERRIDE")||!recovered.contains("XDG_CURRENT_DESKTOP")) {
        const auto values=graphicalSession(user,env,allowed);
        for(auto it=values.cbegin();it!=values.cend();++it)if(!recovered.contains(it.key()))
            env.insert(it.key(),it.value());
    }
    env.insert("HOME",user.home);env.insert("USER",user.name);env.insert("LOGNAME",user.name);
    env.insert("PATH","/usr/local/bin:/usr/bin:/bin");
    QString runtime=env.value("XDG_RUNTIME_DIR");
    if(runtime.isEmpty())runtime=QString("/run/user/%1").arg(user.uid);
    if(QDir::isAbsolutePath(runtime)&&QFileInfo(runtime).isDir()&&QFileInfo(runtime).ownerId()==user.uid) {
        env.insert("XDG_RUNTIME_DIR",runtime);
        if(!env.contains("DBUS_SESSION_BUS_ADDRESS")&&QFileInfo::exists(runtime+"/bus"))
            env.insert("DBUS_SESSION_BUS_ADDRESS","unix:path="+runtime+"/bus");
    } else env.remove("XDG_RUNTIME_DIR");
    // An elevation helper may provide a root-owned Xauthority file. It is
    // unsuitable for the dropped-privilege child, so let Qt use the user's.
    const auto authority=env.value("XAUTHORITY");
    if(authority.isEmpty()||QFileInfo(authority).ownerId()!=user.uid)env.remove("XAUTHORITY");
    return env;
}
Snapshot parseSnapshot(const QByteArray& bytes) {
    Snapshot s;
    if(bytes.size()>16384)return {};
    for(const auto& line:bytes.split('\n')) {
        if(line.startsWith("PALETTE="))s.palette=QString::fromLatin1(line.mid(8));
        else if(line.startsWith("STYLE="))s.style=QString::fromUtf8(line.mid(6));
        else if(line.startsWith("FONT="))s.font=QString::fromUtf8(line.mid(5));
        else if(line.startsWith("ICON="))s.icons=QString::fromUtf8(line.mid(5));
    }
    return s.valid()?s:Snapshot{};
}
Snapshot fromEnvironment() {
    for(const QByteArray prefix:{"LUVAREK_QT_THEME_","ROX_QT_THEME_"}) {
        Snapshot s{qEnvironmentVariable((prefix+"PALETTE").constData()),
                   qEnvironmentVariable((prefix+"STYLE").constData()),
                   qEnvironmentVariable((prefix+"FONT").constData()),
                   qEnvironmentVariable((prefix+"ICON").constData())};
        if(s.valid())return s;
    }
    return {};
}
Snapshot probe(const DesktopUser& user,const QList<Parent>& chain) {
    const QString executable=QFileInfo("/proc/self/exe").symLinkTarget();
    if(!QDir::isAbsolutePath(executable)||!QFileInfo(executable).isFile())return {};
    auto env=probeEnvironment(user,chain);
    const auto username=user.name.toLocal8Bit();
    int n=16;std::vector<gid_t> supplementary(n);
    if(::getgrouplist(username.constData(),user.gid,supplementary.data(),&n)<0) {
        if(n<=0||n>1024)return {};
        supplementary.resize(n);
        if(::getgrouplist(username.constData(),user.gid,supplementary.data(),&n)<0)return {};
    }
    supplementary.resize(n);
    // Use the real display first, then a bounded offscreen fallback if the
    // compositor/display server cannot be reached by the probe.
    for(int attempt=0;attempt<2;++attempt) {
        if(attempt)env.insert("QT_QPA_PLATFORM","offscreen");
        QProcess child;
        child.setProgram(executable);
        child.setArguments({"--theme-snapshot"});
        child.setProcessEnvironment(env);
        child.setWorkingDirectory(user.home);
        child.setStandardErrorFile(QProcess::nullDevice());
        child.setChildProcessModifier([user,supplementary] {
            if(::setgroups(supplementary.size(),supplementary.data())!=0 ||
               ::setgid(user.gid)!=0 || ::setuid(user.uid)!=0 ||
               ::getuid()!=user.uid || ::geteuid()!=user.uid ||
               ::getgid()!=user.gid || ::getegid()!=user.gid ||
               ::prctl(PR_SET_NO_NEW_PRIVS,1,0,0,0)!=0)
                ::_exit(126);
        });
        QElapsedTimer timer;timer.start();
        child.start(QIODevice::ReadOnly);
        if(!child.waitForStarted(500))continue;
        QByteArray output;
        while(child.state()!=QProcess::NotRunning && timer.elapsed()<1800 && output.size()<=16384) {
            child.waitForReadyRead(50);
            output+=child.readAllStandardOutput();
        }
        if(child.state()!=QProcess::NotRunning){child.kill();child.waitForFinished(200);continue;}
        output+=child.readAllStandardOutput();
        if(child.exitStatus()==QProcess::NormalExit && child.exitCode()==0) {
            if(auto result=parseSnapshot(output);result.valid())return result;
        }
        if(env.value("QT_QPA_PLATFORM")=="offscreen")break;
    }
    return {};
}
bool rootHandoff=false;
void isolateRootEnvironment() {
    // Do not redirect privileged settings/cache into the desktop user's home.
    if(const auto* root=::getpwuid(0);root&&root->pw_dir&&root->pw_dir[0]=='/')
        qputenv("HOME",QByteArray(root->pw_dir));
    for(const char* var:{"XDG_CONFIG_HOME","XDG_DATA_HOME","XDG_CACHE_HOME","XDG_STATE_HOME",
                        "FONTCONFIG_FILE","FONTCONFIG_PATH","FONTCONFIG_SYSROOT"}) {
        if(!qEnvironmentVariableIsEmpty(var)&&!trustedRootPath(qEnvironmentVariable(var)))qunsetenv(var);
    }
    for(const char* var:{"XDG_CONFIG_DIRS","XDG_DATA_DIRS"}) {
        if(qEnvironmentVariableIsEmpty(var))continue;
        const auto paths=trustedPaths(qEnvironmentVariable(var).split(':',Qt::SkipEmptyParts));
        if(paths.isEmpty())qunsetenv(var);else qputenv(var,paths.join(':').toUtf8());
    }
    // These paths/styles are resolved in the unprivileged process only.
    // Never pass its plugin configuration into the privileged application.
    for(const char* var:{"QT_PLUGIN_PATH","QT_QPA_PLATFORM_PLUGIN_PATH","QT_QPA_PLATFORMTHEME",
                        "QT_STYLE_OVERRIDE","QT_QPA_GENERIC_PLUGINS","QT_QUICK_CONTROLS_STYLE",
                        "QT_QUICK_CONTROLS_CONF","QT_STYLE_SHEET","GTK_MODULES","GTK_PATH",
                        "GTK3_MODULES","GIO_EXTRA_MODULES","GSETTINGS_SCHEMA_DIR"})
        qunsetenv(var);
}
}

QString encodePalette(const QPalette& palette) {
    QStringList colors;
    auto add=[&](QPalette::ColorGroup group,QPalette::ColorRole role){
        colors<<QString::number(palette.color(group,role).rgba(),16).rightJustified(8,'0');
    };
    for(auto group:groups)for(auto role:roles)add(group,role);
    for(auto group:groups)add(group,QPalette::Accent);
    return colors.join(',');
}
bool decodePalette(const QString& encoded,QPalette& palette) {
    if(encoded.size()!=colorCount*9-1&&encoded.size()!=(colorCount+3)*9-1)return false;
    const auto tokens=encoded.split(',');
    if(tokens.size()!=colorCount&&tokens.size()!=colorCount+3)return false;
    std::vector<QColor> colors;colors.reserve(tokens.size());
    for(const auto& token:tokens) {
        if(token.size()!=8)return false;
        for(QChar c:token)if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')||(c>='A'&&c<='F')))return false;
        bool ok=false;const auto rgba=token.toUInt(&ok,16);if(!ok)return false;
        colors.push_back(QColor::fromRgba(rgba));
    }
    int i=0;
    for(auto group:groups)for(auto role:roles)palette.setColor(group,role,colors[i++]);
    for(auto group:groups)palette.setColor(group,QPalette::Accent,
        tokens.size()==colorCount+3?colors[i++]:palette.color(group,QPalette::Highlight));
    return true;
}
bool Snapshot::valid() const { QPalette test;return decodePalette(palette,test); }

Snapshot prepare() {
    if(::geteuid()!=0){prepareNativeEnvironment();return {};}
    const auto chain=parents();
    const auto user=identifyUser(chain);
    Snapshot snapshot=fromEnvironment();
    rootHandoff=bool(user)||snapshot.valid();
    if(!rootHandoff){prepareNativeEnvironment();return {};}
    if(!snapshot.valid() && user)snapshot=probe(user,chain);
    QStringList candidates{QLibraryInfo::path(QLibraryInfo::PluginsPath)};
    candidates+=qEnvironmentVariable("QT_PLUGIN_PATH").split(':',Qt::SkipEmptyParts);
    const auto paths=trustedPaths(candidates);
    isolateRootEnvironment();
    // Qt's own compiled-in plugin directory and explicitly supplied system
    // directories are allowed; no path from the user's private Qt config.
    if(!paths.isEmpty())QCoreApplication::setLibraryPaths(paths);
    return snapshot;
}

void apply(QApplication& app,const Snapshot& snapshot) {
    if(!rootHandoff){nativeStyle(app);nativeIcons();return;}
    const auto paths=trustedPaths(QCoreApplication::libraryPaths());
    if(!paths.isEmpty())QCoreApplication::setLibraryPaths(paths);
    // Only a root-owned installed style may be recreated, never a user style
    // path or a private Kvantum configuration. The palette remains useful
    // even if an identical native style is unavailable (e.g. on stock Qt).
    const auto name=snapshot.style;
    if(snapshot.valid() && safeName(name) && !name.startsWith("kvantum",Qt::CaseInsensitive) &&
       !name.startsWith("gtk",Qt::CaseInsensitive) && name.compare("fusion",Qt::CaseInsensitive)!=0 &&
       !paths.isEmpty() && app.style() && app.style()->objectName().compare(name,Qt::CaseInsensitive)!=0) {
        for(const auto& key:QStyleFactory::keys())if(key.compare(name,Qt::CaseInsensitive)==0) {
            if(auto* style=QStyleFactory::create(key))app.setStyle(style);
            break;
        }
    }
    QPalette palette=app.palette();
    if(decodePalette(snapshot.palette,palette)) {
        app.setPalette(palette);
        QFont font;
        if(snapshot.font.size()<=512 && !snapshot.font.contains('\n') && font.fromString(snapshot.font) &&
           font.family().size()<=128 && (font.pointSizeF()<0||font.pointSizeF()<=96) &&
           (font.pixelSize()<0||font.pixelSize()<=128))app.setFont(font);
    }
    // Never add paths from the user's private icon directories to root.
    QIcon::setThemeSearchPaths(trustedPaths(QIcon::themeSearchPaths()+QStringList{
        "/usr/share/icons","/usr/local/share/icons","/opt/essora/sonicde/share/icons"}));
    QIcon::setFallbackSearchPaths(trustedPaths(QIcon::fallbackSearchPaths()));
    if(systemIconInstalled(snapshot.icons))QIcon::setThemeName(snapshot.icons);
}
void printSnapshot(QApplication& app) {
    QWidget widget;widget.ensurePolished();
    const auto output=(QStringLiteral("PALETTE=")+encodePalette(widget.palette())+"\nSTYLE="+
        (app.style()?app.style()->objectName():QString())+"\nICON="+QIcon::themeName()+
        "\nFONT="+app.font().toString()+"\n").toUtf8();
    std::fwrite(output.constData(),1,size_t(output.size()),stdout);
}
}
