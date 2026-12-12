#include "WallFlowPage.h"
#include "../themes/TealGold.h"
#include "../core/WallFlowStore.h"
#include "../core/ScrollStep.h"
#include "../widgets/Studio.h"
#include "../UiLanguage.h"
#include <QDialogButtonBox>
#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QGridLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace { QString t(const char *s){return UiLanguage::translate(QString::fromUtf8(s));} }

WallFlowPage::WallFlowPage(const QString &path,const QStringList &roles,ScrollStepDialog::Capture capture,QWidget *parent)
    : QWidget(parent),m_path(path),m_roles(roles),m_capture(std::move(capture))
{
    setObjectName("WallFlowPage");
    auto *layout=new QVBoxLayout(this);layout->setContentsMargins(8,8,8,8);layout->setSpacing(6);
    TealGold::section(layout,"wall",t("Flow Wall"));
    auto *hint=Studio::label(t("Urutan: cari Wall, pilih Wall, tutup popup, lalu upgrade. Berlaku untuk kedua mode."),"HintText");hint->setWordWrap(true);layout->addWidget(hint);
    m_actions=new QWidget;auto *bar=new QHBoxLayout(m_actions);bar->setContentsMargins(0,0,0,0);bar->setSpacing(4);
    auto *add=Studio::action(t("Tambah langkah"),Studio::Plus,"PrimaryButton");add->setObjectName("WallAdd");
    auto *editButton=Studio::action(t("Edit"),Studio::Settings);editButton->setObjectName("WallEdit");
    auto *up=new QPushButton("↑");up->setObjectName("WallUp");up->setFixedWidth(28);up->setToolTip(t("Naik"));
    auto *down=new QPushButton("↓");down->setObjectName("WallDown");down->setFixedWidth(28);down->setToolTip(t("Turun"));
    auto *remove=Studio::action(t("Hapus"),Studio::Trash,"DangerButton");remove->setObjectName("WallDelete");
    auto *reset=new QPushButton(t("Reset"));reset->setObjectName("WallReset");
    for(auto *b:{add,editButton,up,down,remove,reset})bar->addWidget(b);bar->addStretch();layout->addWidget(m_actions);
    m_tree=new QTreeWidget;m_tree->setObjectName("WallSteps");m_tree->setRootIsDecorated(false);m_tree->setColumnCount(2);
    m_tree->setAlternatingRowColors(true);
    m_tree->setHeaderLabels({t("Langkah"),t("Pengaturan")});m_tree->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tree->setTextElideMode(Qt::ElideNone);m_tree->header()->setSectionResizeMode(0,QHeaderView::ResizeToContents);m_tree->header()->setSectionResizeMode(1,QHeaderView::Stretch);
    layout->addWidget(m_tree,1);
    m_status=Studio::label(QString(),"HintText");m_status->setWordWrap(true);layout->addWidget(m_status);
    auto selected=[this](){return m_tree->indexOfTopLevelItem(m_tree->currentItem());};
    connect(add,&QPushButton::clicked,this,[this](){edit(-1);});
    connect(editButton,&QPushButton::clicked,this,[this,selected](){if(selected()>=0)edit(selected());});
    connect(m_tree,&QTreeWidget::itemDoubleClicked,this,[this,selected](){if(selected()>=0)edit(selected());});
    connect(up,&QPushButton::clicked,this,[this](){move(-1);});connect(down,&QPushButton::clicked,this,[this](){move(1);});
    connect(remove,&QPushButton::clicked,this,[this,selected](){if(m_running||m_loadFailed||selected()<0)return;auto root=m_root;auto steps=root["steps"].toArray();int i=selected();steps.removeAt(i);root["steps"]=steps;save(root,std::min(i,int(steps.size())-1));});
    connect(reset,&QPushButton::clicked,this,[this](){if(m_running)return;if(QMessageBox::question(this,t("Flow Wall"),t("Ganti Flow Wall dengan langkah bawaan?"))!=QMessageBox::Yes)return;auto root=m_root;root["version"]=3;root["steps"]=WallFlowStore::defaults();save(root,0);});
    m_updateButtons=[=,this](){int i=selected();bool ok=i>=0&&!m_running&&!m_loadFailed;editButton->setEnabled(ok);remove->setEnabled(ok);up->setEnabled(ok&&i>0);down->setEnabled(ok&&i+1<m_tree->topLevelItemCount());add->setEnabled(!m_running&&!m_loadFailed);};
    connect(m_tree,&QTreeWidget::itemSelectionChanged,this,m_updateButtons);
    refresh();m_updateButtons();UiLanguage::apply(this);
}

void WallFlowPage::setRuntimeRunning(bool running){m_running=running;m_actions->setEnabled(!running);if(m_updateButtons)m_updateButtons();}

void WallFlowPage::refresh()
{
    QString error;m_root=WallFlowStore::load(m_path,&error);m_loadFailed=!error.isEmpty();
    m_tree->clear();const auto steps=m_root["steps"].toArray();
    for(int i=0;i<steps.size();++i){const auto s=steps[i].toObject();const auto a=s["action"].toString();QString detail;
        if(ScrollStep::isScroll(a)){ScrollStep scroll;ScrollStep::parse(s,&scroll);const auto end=scroll.endPercent();
            detail=QString("%1 · (%2%, %3%) → (%4%, %5%)\n%6 ms · %7× · %8")
                .arg(scroll.direction).arg(scroll.x).arg(scroll.y).arg(end.x()).arg(end.y()).arg(scroll.durationMs).arg(scroll.count).arg(scroll.untilRole.isEmpty()?t("Tanpa target"):scroll.untilRole);
        }else if(a=="CHECK_WORKER")detail=t("Builder tersedia > 0. Atur indikator di Tools > Otomasi.");
        else if(a=="WAIT")detail=QString::number(s["value"].toDouble())+" s";
        else detail=s["role"].toString()+QString(" · %1×").arg(s["value"].toInt(1))+(s["skippable"].toBool()?" · "+t("Opsional"):QString());
        auto *row=new QTreeWidgetItem(m_tree,{QString("%1  %2").arg(i+1,2,10,QLatin1Char('0')).arg(a),detail});row->setToolTip(1,detail);
    }
    if(!error.isEmpty())m_status->setText(error);
    else m_status->setText(steps.isEmpty()?t("Flow kosong: upgrade Wall dilewati."):t("Semua profil · Disimpan otomatis. Upgrade dimulai setelah semua langkah selesai."));
    if(m_tree->topLevelItemCount()>0)m_tree->setCurrentItem(m_tree->topLevelItem(0));
}

bool WallFlowPage::save(const QJsonObject &root,int selection)
{
    QString error;if(!WallFlowStore::save(m_path,root,&error)){QMessageBox::warning(this,t("Flow Wall"),error);return false;}
    refresh();if(selection>=0&&selection<m_tree->topLevelItemCount())m_tree->setCurrentItem(m_tree->topLevelItem(selection));return true;
}

void WallFlowPage::move(int delta)
{
    if(m_running||m_loadFailed)return;int i=m_tree->indexOfTopLevelItem(m_tree->currentItem());auto root=m_root;auto steps=root["steps"].toArray();int j=i+delta;
    if(i<0||j<0||j>=steps.size())return;const QJsonValue s=steps[i];steps.replace(i,steps[j]);steps.replace(j,s);root["steps"]=steps;save(root,j);
}

void WallFlowPage::edit(int index)
{
    if(m_running||m_loadFailed)return;
    auto root=m_root;auto steps=root["steps"].toArray();QJsonObject step=index>=0?steps[index].toObject():QJsonObject{{"action","SCROLL"}};
    if(index<0||!ScrollStep::isScroll(step["action"].toString())) {
        QDialog dialog(this);dialog.setObjectName("WallActionDialog");dialog.setWindowTitle(t("Langkah Wall"));auto *v=new QVBoxLayout(&dialog);
        dialog.resize(370,260);
        TealGold::dialogHeader(&dialog,v,"wall");
        auto *action=new Studio::ComboBox;action->setObjectName("WallAction");action->addItems({"SCROLL","CLICK_ROLE","WAIT","CHECK_WORKER"});action->setCurrentText(step["action"].toString());v->addWidget(action);
        auto *role=new Studio::ComboBox;role->setObjectName("WallRole");role->addItems(m_roles);role->setCurrentText(step["role"].toString("builder"));v->addWidget(role);
        auto *caption=new QLabel;v->addWidget(caption);auto *value=new QDoubleSpinBox;value->setObjectName("WallValue");value->setValue(step["value"].toDouble(1));v->addWidget(value);
        auto *optional=new QCheckBox(t("Lewati jika tombol tidak terlihat"));optional->setObjectName("WallOptional");optional->setChecked(step["skippable"].toBool());v->addWidget(optional);
        auto update=[=](){const auto a=action->currentText();optional->setVisible(a=="CLICK_ROLE");role->setVisible(a=="CLICK_ROLE");value->setVisible(a=="CLICK_ROLE"||a=="WAIT");caption->setVisible(a=="CLICK_ROLE"||a=="WAIT");caption->setText(a=="WAIT"?t("Jeda (detik)"):t("Jumlah klik"));value->setDecimals(a=="WAIT"?2:0);value->setRange(a=="WAIT"?0:1,a=="WAIT"?60:50);};
        connect(action,qOverload<int>(&QComboBox::currentIndexChanged),&dialog,[update](int){update();});update();
        auto *buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);v->addWidget(buttons);connect(buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);UiLanguage::apply(&dialog);
        if(dialog.exec()!=QDialog::Accepted)return;step["action"]=action->currentText();step["value"]=value->value();step["role"]=role->currentText();step["skippable"]=action->currentText()=="CLICK_ROLE" && optional->isChecked();
    }
    if(ScrollStep::isScroll(step["action"].toString())){
        if(index<0)step=WallFlowStore::defaults().at(3).toObject();
        ScrollStepDialog dialog(step,m_roles,m_capture,this);if(dialog.exec()!=QDialog::Accepted)return;step=dialog.resultStep();
    }
    if(index<0){steps.append(step);index=steps.size()-1;}else steps.replace(index,step);
    root["version"]=3;root["steps"]=steps;save(root,index);
}
