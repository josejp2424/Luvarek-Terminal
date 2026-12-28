// Copyright (C) 2026 Essora Project
// SPDX-License-Identifier: GPL-3.0-only
#include "preferences.h"
#include "i18n.h"
#include <qtermwidget.h>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QTabWidget>
#include <QFontComboBox>
#include <QComboBox>
#include <QSpinBox>
#include <QCheckBox>
#include <QLineEdit>
#include <QPushButton>
#include <QToolButton>
#include <QLabel>
#include <QDialogButtonBox>
#include <QInputDialog>
#include <QMessageBox>
#include <QColorDialog>
#include <QFileDialog>
#include <QSignalBlocker>
#include <QPixmap>
#include <QIcon>
#include <QFileInfo>
#include <QGridLayout>
#include <QGroupBox>

static QSpinBox* spin(int lo,int hi,QWidget* parent) {auto* s=new QSpinBox(parent);s->setRange(lo,hi);return s;}
Preferences::Preferences(Settings& s,QWidget* parent) : QDialog(parent), settings(s), profiles(s.profiles) {
    setWindowTitle(trL("preferences")); setWindowIcon(parent->windowIcon()); resize(620,510);
    auto *outer=new QVBoxLayout(this); outer->setContentsMargins(18,18,18,16); outer->setSpacing(14);
    auto *row=new QHBoxLayout;
    row->addWidget(new QLabel(trL("profile"),this));
    profileBox=new QComboBox(this); row->addWidget(profileBox,1);
    auto* add=new QPushButton(trL("newProfile"),this); removeProfile=new QPushButton(trL("remove"),this);
    row->addWidget(add);row->addWidget(removeProfile);outer->addLayout(row);
    auto* tabs=new QTabWidget(this); outer->addWidget(tabs,1);
    auto page=[&](const char* label) {
        auto* w=new QWidget(tabs);auto* form=new QFormLayout(w);form->setContentsMargins(18,18,18,18);form->setSpacing(12);tabs->addTab(w,trL(label));return form;
    };
    auto *appearance=page("appearance");
    font=new QFontComboBox(this); font->setFontFilters(QFontComboBox::MonospacedFonts);
    fontSize=spin(5,72,this); fontSize->setSuffix(" pt");
    auto* fontRow=new QHBoxLayout; fontRow->addWidget(font,1);fontRow->addWidget(fontSize);
    appearance->addRow(trL("font"),fontRow);
    colors=new QComboBox(this);colors->addItem(trL("systemTheme"),"system");colors->addItem(trL("customColors"),"custom");
    auto schemes=QTermWidget::availableColorSchemes();schemes.sort();
    for(const auto& name:schemes) if(name!="system" && name!="custom") colors->addItem(schemeDisplayName(name),name);
    appearance->addRow(trL("scheme"),colors);
    front=new QPushButton(this);back=new QPushButton(this);
    auto* colorRow=new QHBoxLayout;colorRow->addWidget(front);colorRow->addWidget(back);appearance->addRow(trL("colors"),colorRow);
    cursor=new QComboBox(this);cursor->addItems({trL("block"),trL("underline"),trL("ibeam")});appearance->addRow(trL("cursor"),cursor);
    blink=new QCheckBox(trL("blink"),this);appearance->addRow(blink);
    bold=new QCheckBox(trL("bold"),this);appearance->addRow(bold);
    margin=spin(0,24,this);margin->setSuffix(" px");appearance->addRow(trL("margin"),margin);
    auto* behavior=page("behavior");
    shell=new QLineEdit(this);shell->setPlaceholderText(trL("defaultShell"));auto* browse=new QToolButton(this);browse->setText("…");browse->setToolTip(trL("browseShell"));
    auto* shellRow=new QHBoxLayout;shellRow->addWidget(shell,1);shellRow->addWidget(browse);behavior->addRow(trL("shell"),shellRow);
    auto* historyInfo=new QLabel(trL("unlimitedHistory"),this);historyInfo->setWordWrap(true);historyInfo->setToolTip(trL("historyDisk"));behavior->addRow(trL("history"),historyInfo);
    scrollbar=new QComboBox(this);scrollbar->addItems({trL("hidden"),trL("left"),trL("right")});behavior->addRow(trL("scrollbar"),scrollbar);
    bell=new QCheckBox(trL("bell"),this);behavior->addRow(bell);
    paste=new QCheckBox(trL("confirmPaste"),this);behavior->addRow(paste);
    output=new QCheckBox(trL("scrollOutput"),this);behavior->addRow(output);
    auto* welcome=page("welcome");
    welcome->setSpacing(8);
    welcomeEnabled=new QCheckBox(trL("welcomeEnabled"),this);welcomeEnabled->setObjectName("welcomeEnabled");
    welcome->addRow(welcomeEnabled);
    auto* explanation=new QLabel(trL("welcomeHint"),this);
    explanation->setWordWrap(true);welcome->addRow(explanation);
    welcomeImage=new QCheckBox(trL("welcomeImage"),this);welcomeImage->setObjectName("welcomeImage");welcome->addRow(welcomeImage);
    welcomePath=new QLineEdit(this);welcomePath->setObjectName("welcomePath");welcomePath->setReadOnly(true);
    welcomePath->setPlaceholderText(trL("welcomeDefaultImage"));
    auto* choose=welcomeChooseButton=new QPushButton(trL("welcomeChoose"),this);
    auto* defaultImage=welcomeDefaultButton=new QPushButton(trL("welcomeDefaultImage"),this);
    auto* imagePathRow=new QHBoxLayout;
    imagePathRow->addWidget(welcomePath,1);imagePathRow->addWidget(choose);imagePathRow->addWidget(defaultImage);
    welcome->addRow(imagePathRow);
    welcomeSize=spin(64,256,this);welcomeSize->setObjectName("welcomeSize");welcomeSize->setSingleStep(16);welcomeSize->setSuffix(" px");
    welcomePreview=new QLabel(this);welcomePreview->setFixedSize(74,74);welcomePreview->setAlignment(Qt::AlignCenter);
    auto* sizeRow=new QHBoxLayout;sizeRow->addWidget(welcomeSize);sizeRow->addWidget(welcomePreview);sizeRow->addStretch();
    welcome->addRow(trL("welcomeSize"),sizeRow);
    auto* fields=new QGroupBox(trL("welcomeFields"),this);
    welcomeFieldsBox=fields;
    auto* fieldGrid=new QGridLayout(fields);
    for(int i=0;i<10;++i) {
        welcomeField[i]=new QCheckBox(trL(welcomeFields[i]),fields);
        welcomeField[i]->setObjectName(QStringLiteral("welcomeField%1").arg(i));
        fieldGrid->addWidget(welcomeField[i],i/2,i%2);
    }
    welcome->addRow(fields);
    connect(welcomeEnabled,&QCheckBox::toggled,this,[this,choose,defaultImage,fields](bool enabled){
        welcomeImage->setEnabled(enabled); fields->setEnabled(enabled);
        choose->setEnabled(enabled&&welcomeImage->isChecked());
        defaultImage->setEnabled(enabled&&welcomeImage->isChecked());updateWelcome();
    });
    connect(welcomeImage,&QCheckBox::toggled,this,[this,choose,defaultImage](bool enabled){
        choose->setEnabled(enabled&&welcomeEnabled->isChecked());
        defaultImage->setEnabled(enabled&&welcomeEnabled->isChecked());updateWelcome();
    });
    connect(welcomeSize,&QSpinBox::valueChanged,this,[this]{updateWelcome();});
    connect(choose,&QPushButton::clicked,this,[this]{
        const auto path=QFileDialog::getOpenFileName(this,trL("welcomeChoose"),welcomePath->text(),trL("welcomeImageFiles")+" (*.png *.jpg *.jpeg *.webp)");
        if(path.isEmpty())return;
        if(readWelcomeImage(path,welcomeSize->value()).isNull()){
            QMessageBox::warning(this,trL("welcome"),trL("welcomeInvalidImage"));return;
        }
        welcomePath->setText(path);updateWelcome();
    });
    connect(defaultImage,&QPushButton::clicked,this,[this]{welcomePath->clear();updateWelcome();});
    loadWelcome(s.welcome);
    auto* prompt=page("prompt");
    promptStyle=new QComboBox(this);promptStyle->setObjectName("promptStyle");
    promptStyle->addItems({trL("promptSystem"),trL("promptClassic"),trL("promptModern")});
    prompt->addRow(trL("promptStyle"),promptStyle);
    promptUser=new QCheckBox(trL("promptUser"),this);promptUser->setObjectName("promptUser");prompt->addRow(promptUser);
    promptHost=new QCheckBox(trL("welcomeHost"),this);promptHost->setObjectName("promptHost");prompt->addRow(promptHost);
    promptGit=new QCheckBox(trL("promptGit"),this);promptGit->setObjectName("promptGit");prompt->addRow(promptGit);
    auto* promptHint=new QLabel(trL("promptHint"),this);promptHint->setWordWrap(true);prompt->addRow(promptHint);
    connect(promptStyle,&QComboBox::currentIndexChanged,this,[this](int index){
        promptUser->setEnabled(index!=0);promptHost->setEnabled(index!=0);promptGit->setEnabled(index!=0);
    });
    loadPrompt(s.prompt);
    auto* window=page("window");
    status=new QCheckBox(trL("showStatus"),this);status->setChecked(s.showStatus);window->addRow(status);
    toolbar=new QCheckBox(trL("showToolbar"),this);toolbar->setChecked(s.showToolbar);window->addRow(toolbar);
    confirmClose=new QCheckBox(trL("confirmClose"),this);confirmClose->setChecked(s.confirmClose);window->addRow(confirmClose);
    auto* buttons=new QDialogButtonBox(QDialogButtonBox::Save|QDialogButtonBox::Cancel,this);
    buttons->button(QDialogButtonBox::Save)->setText(trL("save"));
    buttons->button(QDialogButtonBox::Cancel)->setText(trL("cancel"));
    auto* reset=buttons->addButton(trL("restore"),QDialogButtonBox::ResetRole);
    outer->addWidget(buttons);
    fillProfiles(s.current);
    connect(profileBox,&QComboBox::currentIndexChanged,this,[this](int index){
        const QString name=profileBox->itemData(index).toString();
        if(name.isEmpty()||name==editing)return;
        if(!storeProfile()){QSignalBlocker b(profileBox);profileBox->setCurrentIndex(profileBox->findData(editing));return;}
        loadProfile(name);
    });
    connect(add,&QPushButton::clicked,this,[this]{
        if(!storeProfile())return;
        bool ok=false;const auto name=QInputDialog::getText(this,trL("newProfile"),trL("profileName"),QLineEdit::Normal,QString(),&ok).trimmed();
        if(!ok||name.isEmpty())return;
        if(name.contains('/')||name.contains('\\')||name.contains(QChar('\n'))||profiles.contains(name)){
            QMessageBox::warning(this,trL("preferences"),trL("invalidProfile"));return;
        }
        profiles.insert(name,profiles.value(editing));fillProfiles(name);
    });
    connect(removeProfile,&QPushButton::clicked,this,[this]{
        if(profiles.size()<=1)return;
        profiles.remove(editing);fillProfiles(profiles.firstKey());
    });
    connect(reset,&QPushButton::clicked,this,[this,tabs,welcome,prompt]{
        if(tabs->currentWidget()==welcome->parentWidget())loadWelcome(WelcomeSettings());
        else if(tabs->currentWidget()==prompt->parentWidget())loadPrompt(PromptSettings());
        else {profiles[editing]=Profile();loadProfile(editing);}
    });
    connect(colors,&QComboBox::currentIndexChanged,this,[this]{updateButtons();});
    connect(front,&QPushButton::clicked,this,[this]{auto c=QColorDialog::getColor(foreground,this,trL("foreground"));if(c.isValid()){foreground=c;updateColors();}});
    connect(back,&QPushButton::clicked,this,[this]{auto c=QColorDialog::getColor(background,this,trL("background"));if(c.isValid()){background=c;updateColors();}});
    connect(browse,&QToolButton::clicked,this,[this]{auto f=QFileDialog::getOpenFileName(this,trL("shell"),"/bin");if(!f.isEmpty())shell->setText(f);});
    connect(buttons,&QDialogButtonBox::accepted,this,&Preferences::accept);
    connect(buttons,&QDialogButtonBox::rejected,this,&QDialog::reject);
}
void Preferences::fillProfiles(const QString& name) {
    QSignalBlocker b(profileBox);profileBox->clear();for(const auto& id:profiles.keys())profileBox->addItem(profileDisplayName(id),id);profileBox->setCurrentIndex(profileBox->findData(name));loadProfile(name);
}
void Preferences::loadProfile(const QString& name) {
    editing=name;const auto p=profiles.value(name);
    font->setCurrentFont(p.font);fontSize->setValue(qBound(5,p.font.pointSize()>0?p.font.pointSize():11,72));
    int idx=colors->findData(p.scheme);colors->setCurrentIndex(idx>=0?idx:0);foreground=p.foreground;background=p.background;
    scrollbar->setCurrentIndex(p.scrollbar);cursor->setCurrentIndex(p.cursor);margin->setValue(p.margin);
    blink->setChecked(p.blink);bold->setChecked(p.bold);bell->setChecked(p.bell);paste->setChecked(p.confirmPaste);
    output->setChecked(p.scrollOnOutput);shell->setText(p.shell);removeProfile->setEnabled(profiles.size()>1);updateColors();updateButtons();
}
void Preferences::updateColors() {
    for(auto pair:{qMakePair(front,foreground),qMakePair(back,background)}) {
        QPixmap pix(20,14);pix.fill(pair.second);pair.first->setIcon(QIcon(pix));
    }
    front->setText(trL("foreground"));back->setText(trL("background"));
}
void Preferences::updateButtons(){const bool custom=colors->currentData()=="custom";front->setEnabled(custom);back->setEnabled(custom);}
bool Preferences::storeProfile(){
    if(editing.isEmpty())return true;
    const auto sh=shell->text().trimmed();
    if(!sh.isEmpty()&&(!QFileInfo(sh).isAbsolute()||!QFileInfo(sh).isExecutable()||!QFileInfo(sh).isFile())){
        QMessageBox::warning(this,trL("preferences"),trL("invalidShell"));return false;
    }
    auto& p=profiles[editing];p.font=font->currentFont();p.font.setPointSize(fontSize->value());
    p.scheme=colors->currentData().toString();p.foreground=foreground;p.background=background;
    p.scrollbar=scrollbar->currentIndex();p.cursor=cursor->currentIndex();p.margin=margin->value();
    p.blink=blink->isChecked();p.bold=bold->isChecked();p.bell=bell->isChecked();p.confirmPaste=paste->isChecked();
    p.scrollOnOutput=output->isChecked();p.shell=sh;return true;
}
WelcomeSettings Preferences::collectWelcome() const {
    WelcomeSettings w;
    w.enabled=welcomeEnabled->isChecked();w.image=welcomeImage->isChecked();
    w.path=welcomePath->text();w.size=welcomeSize->value();w.fields=0;
    for(unsigned i=0;i<10;++i)if(welcomeField[i]->isChecked())w.fields|=1u<<i;
    return w;
}
void Preferences::loadWelcome(const WelcomeSettings& w) {
    welcomePath->setText(w.path);welcomeSize->setValue(w.size);
    welcomeEnabled->setChecked(w.enabled);welcomeImage->setChecked(w.image);
    for(unsigned i=0;i<10;++i)welcomeField[i]->setChecked(w.fields&(1u<<i));
    updateWelcome();
}
void Preferences::updateWelcome() {
    const bool active=welcomeEnabled->isChecked()&&welcomeImage->isChecked();
    welcomeImage->setEnabled(welcomeEnabled->isChecked());
    welcomeFieldsBox->setEnabled(welcomeEnabled->isChecked());
    welcomeChooseButton->setEnabled(active);welcomeDefaultButton->setEnabled(active);
    welcomePath->setEnabled(active);welcomeSize->setEnabled(active);welcomePreview->setEnabled(active);
    QImage img=readWelcomeImage(welcomePath->text(),welcomeSize->value());
    const bool missing=img.isNull();
    if(missing)img=readWelcomeImage({},welcomeSize->value());
    welcomePreview->setPixmap(active?QPixmap::fromImage(img.scaled(70,70,Qt::KeepAspectRatio,Qt::SmoothTransformation)):QPixmap());
    welcomePreview->setToolTip(missing?trL("welcomeInvalidImage"):QString());
}
void Preferences::loadPrompt(const PromptSettings& p){
    promptStyle->setCurrentIndex(p.style);promptUser->setChecked(p.user);
    promptHost->setChecked(p.host);promptGit->setChecked(p.git);
    promptUser->setEnabled(p.style!=0);promptHost->setEnabled(p.style!=0);promptGit->setEnabled(p.style!=0);
}
void Preferences::accept(){
    if(!storeProfile())return;
    settings.prompt={promptStyle->currentIndex(),promptUser->isChecked(),promptHost->isChecked(),promptGit->isChecked()};
    settings.profiles=profiles;settings.current=editing;settings.showStatus=status->isChecked();
    settings.showToolbar=toolbar->isChecked();settings.confirmClose=confirmClose->isChecked();settings.welcome=collectWelcome();settings.save();
    QDialog::accept();
}
