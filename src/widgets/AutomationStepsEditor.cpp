#include "AutomationStepsEditor.h"
#include "../themes/TealGold.h"
#include "ScrollStepDialog.h"
#include "Studio.h"
#include "../core/AssetLibrary.h"
#include "../core/VisionEngine.h"
#include "../core/ScrollStep.h"
#include "../UiLanguage.h"
#include <QCheckBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QLabel>
#include <QTreeWidget>
#include <QVBoxLayout>
namespace { QString t(const char *s){return UiLanguage::translate(QString::fromUtf8(s));} }
AutomationStepsEditor::AutomationStepsEditor(AssetLibrary *assets,VisionEngine *vision,bool upgrade,QWidget *parent)
    :QWidget(parent),m_assets(assets),m_vision(vision),m_upgrade(upgrade)
{
    setObjectName("AutomationStepsEditor");auto *layout=new QVBoxLayout(this);layout->setContentsMargins(0,0,0,0);
    auto *bar=new QHBoxLayout;bar->setSpacing(4);
    auto *add=Studio::action(t("Tambah langkah"),Studio::Plus,"PrimaryButton");
    auto *editButton=Studio::action(t("Edit"),Studio::Settings);
    auto *up=new QPushButton("↑");auto *down=new QPushButton("↓");up->setFixedWidth(28);down->setFixedWidth(28);
    auto *remove=Studio::action(t("Hapus"),Studio::Trash,"DangerButton");
    for(auto *b:{add,editButton,up,down,remove})bar->addWidget(b);bar->addStretch();layout->addLayout(bar);
    m_tree=new QTreeWidget;m_tree->setObjectName("AutomationSteps");m_tree->setRootIsDecorated(false);
    m_tree->setHeaderLabels({t("Langkah"),t("Pengaturan")});m_tree->setWordWrap(true);m_tree->setTextElideMode(Qt::ElideNone);
    m_tree->header()->setSectionResizeMode(0,QHeaderView::ResizeToContents);m_tree->header()->setSectionResizeMode(1,QHeaderView::Stretch);
    m_tree->setMinimumHeight(120);layout->addWidget(m_tree,1);
    auto selected=[this]{return m_tree->indexOfTopLevelItem(m_tree->currentItem());};
    connect(add,&QPushButton::clicked,this,[this]{edit(-1);});
    connect(editButton,&QPushButton::clicked,this,[this,selected]{if(selected()>=0)edit(selected());});
    connect(m_tree,&QTreeWidget::itemDoubleClicked,this,[this,selected]{if(selected()>=0)edit(selected());});
    connect(up,&QPushButton::clicked,this,[this]{move(-1);});connect(down,&QPushButton::clicked,this,[this]{move(1);});
    connect(remove,&QPushButton::clicked,this,[this,selected]{int i=selected();if(i<0)return;m_steps.removeAt(i);refresh(std::min(i,int(m_steps.size())-1));});
}
void AutomationStepsEditor::setSteps(const QJsonArray &steps){m_steps=steps;refresh();}
void AutomationStepsEditor::refresh(int selected)
{
    m_tree->clear();for(int i=0;i<m_steps.size();++i){const auto s=m_steps[i].toObject();auto detail=s.value("role").toString();const auto id=s.value("asset_id").toString();
        if(!id.isEmpty()){const auto *a=m_assets->findById(id);detail=a?a->name:id+" (missing)";}
        const auto action=s.value("action").toString();
        if(action=="WAIT"||action=="VERIFY_STARTED")detail+=QString(" · %1 s").arg(s.value("value").toDouble());
        if(action=="CHECK_WORKER")detail=t("Tersedia > 0; hasil tidak jelas dilewati.");
        if(action=="SELECT_TARGET")detail=t("Aset target pada baris ini");
        if(ScrollStep::isScroll(action)){ScrollStep sc;QString error;if(ScrollStep::parse(s,&sc,&error))detail=QString("%1 · %2% · %3×").arg(sc.direction).arg(sc.distance).arg(sc.count);else detail=error;}
        if(s.value("optional").toBool())detail+=" · "+t("Opsional");
        auto *item=new QTreeWidgetItem(m_tree,{QString("%1  %2").arg(i+1,2,10,QLatin1Char('0')).arg(action),detail});item->setToolTip(1,detail);
    }
    if(selected>=0&&selected<m_tree->topLevelItemCount())m_tree->setCurrentItem(m_tree->topLevelItem(selected));
}
void AutomationStepsEditor::move(int delta)
{
    int i=m_tree->indexOfTopLevelItem(m_tree->currentItem()),j=i+delta;if(i<0||j<0||j>=m_steps.size())return;
    const QJsonValue item=m_steps[i];m_steps.replace(i,m_steps[j]);m_steps.replace(j,item);refresh(j);
}
void AutomationStepsEditor::edit(int index)
{
    QJsonObject step=index<0?QJsonObject{{"action","WAIT"},{"value",0.5}}:m_steps[index].toObject();
    QDialog dialog(this);dialog.setWindowTitle(t("Langkah otomasi"));dialog.resize(400,260);auto *outer=new QVBoxLayout(&dialog);
    TealGold::dialogHeader(&dialog,outer,"tools");
    auto *form=new QFormLayout;
    form->setRowWrapPolicy(QFormLayout::WrapLongRows);
    outer->addLayout(form);
    auto *action=new Studio::ComboBox;action->addItems({"CLICK_ASSET","CLICK_ROLE","WAIT","SCROLL","ADB_BACK"});
    if(m_upgrade)action->addItems({"CHECK_WORKER","SELECT_TARGET","CONFIRM_UPGRADE","VERIFY_STARTED"});
    if(ScrollStep::isScroll(step.value("action").toString()))step["action"]="SCROLL";
    action->setCurrentText(step.value("action").toString());form->addRow(t("Aksi"),action);
    auto *asset=new Studio::ComboBox;asset->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);asset->setMinimumContentsLength(12);asset->setProperty("uiTranslateEmptyItem",true);asset->addItem(t("Pilih aset"),QString());
    auto *role=new Studio::ComboBox;role->setEditable(true);role->addItem("builder");
    for(const auto &a:m_assets->assets()){if(a.enabled)asset->addItem(a.name,a.id);if(!a.role.isEmpty()&&role->findText(a.role)<0)role->addItem(a.role);}
    int ai=asset->findData(step.value("asset_id").toString());asset->setCurrentIndex(std::max(0,ai));role->setCurrentText(step.value("role").toString());
    auto *assetLabel=new QLabel(t("Aset"));auto *roleLabel=new QLabel(t("Role"));form->addRow(assetLabel,asset);form->addRow(roleLabel,role);
    auto *seconds=new QDoubleSpinBox;seconds->setRange(0,120);seconds->setDecimals(2);seconds->setValue(step.value("value").toDouble(1));auto *secLabel=new QLabel(t("Jeda / timeout (s)"));form->addRow(secLabel,seconds);
    auto *optional=new QCheckBox(t("Opsional"));optional->setChecked(step.value("optional").toBool());optional->setVisible(!m_upgrade);outer->addWidget(optional);
    auto update=[=]{const auto a=action->currentText();bool assetAction=a=="CLICK_ASSET"||a=="CONFIRM_UPGRADE"||a=="VERIFY_STARTED";asset->setVisible(assetAction);assetLabel->setVisible(assetAction);role->setVisible(a=="CLICK_ROLE");roleLabel->setVisible(a=="CLICK_ROLE");bool timed=a=="WAIT"||a=="VERIFY_STARTED";seconds->setVisible(timed);secLabel->setVisible(timed);};
    connect(action,qOverload<int>(&QComboBox::currentIndexChanged),&dialog,[update](int){update();});update();
    auto *buttons=new QDialogButtonBox(QDialogButtonBox::Save|QDialogButtonBox::Cancel);outer->addWidget(buttons);connect(buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);UiLanguage::apply(&dialog);
    if(dialog.exec()!=QDialog::Accepted)return;step["action"]=action->currentText();step["asset_id"]=asset->currentData().toString();step["role"]=role->currentText();step["value"]=seconds->value();step["optional"]=!m_upgrade&&optional->isChecked();step["skippable"]=false;
    if(step.value("action")=="SCROLL") {
        QStringList roles;for(int i=0;i<role->count();++i)roles<<role->itemText(i);
        ScrollStepDialog scroll(step,roles,[this](QString *e){return m_vision->captureScreenshot(e);},this);if(scroll.exec()!=QDialog::Accepted)return;step=scroll.resultStep();
    }
    if(index<0){m_steps.append(step);index=m_steps.size()-1;}else m_steps.replace(index,step);refresh(index);
}
