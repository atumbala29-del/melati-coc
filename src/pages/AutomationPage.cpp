#include "AutomationPage.h"
#include "../themes/TealGold.h"
#include "../core/ProfileManager.h"
#include "../core/AssetLibrary.h"
#include "../core/VisionEngine.h"
#include "../core/OcrEngine.h"
#include "../core/WorkerReader.h"
#include "../core/AutomationConfig.h"
#include "../core/ZoomStep.h"
#include "../core/CustomPinch.h"
#include "../widgets/ZoomCaptureDialog.h"
#include "../widgets/AutomationStepsEditor.h"
#include "../widgets/Studio.h"
#include "../UiLanguage.h"
#include <QCheckBox>
#include <QHBoxLayout>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPainter>
#include <QProcess>
#include <QThread>
#include <algorithm>
#include <QImage>
#include <QScrollArea>
#include <QTabWidget>
#include <QTreeWidget>
#include <QVBoxLayout>
namespace {
QString t(const char *s){return UiLanguage::translate(QString::fromUtf8(s));}
QComboBox *assetPicker(AssetLibrary *assets,const QString &id,QWidget *parent=nullptr){
    auto *c=new Studio::ComboBox(parent);c->setMinimumWidth(0);c->setMinimumContentsLength(12);c->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    c->setProperty("uiTranslateEmptyItem",true);c->addItem(t("Pilih aset"),QString());for(const auto &a:assets->assets())if(a.enabled)c->addItem(a.name,a.id);
    if(!id.isEmpty()&&c->findData(id)<0)c->addItem(id+" (missing)",id);c->setCurrentIndex(std::max(0,c->findData(id)));return c;
}
QWidget *scrollPage(QWidget *body) { return TealGold::scroll(body); }
}
AutomationPage::AutomationPage(ProfileManager *profiles,AssetLibrary *assets,VisionEngine *vision,OcrEngine *ocr,QWidget *parent)
    :QWidget(parent),m_profiles(profiles),m_assets(assets),m_vision(vision),m_ocr(ocr)
{
    setObjectName("AutomationPage");auto *outer=new QVBoxLayout(this);outer->setContentsMargins(0,0,0,0);outer->setSpacing(5);
    auto *bar = TealGold::section(outer,"tools",t("Otomasi"));
    auto *saveButton = Studio::action(t("Simpan"),Studio::Save,"PrimaryButton");
    saveButton->setObjectName("AutomationSave");
    bar->addWidget(saveButton);
    auto *tabs = new QTabWidget;
    tabs->setObjectName("AutomationTabs");
    tabs->setUsesScrollButtons(true);
    tabs->setElideMode(Qt::ElideNone);
    m_body=tabs;
    outer->addWidget(tabs,1);
    auto *workers=new QWidget;auto *workerLayout=new QVBoxLayout(workers);workerLayout->setContentsMargins(8,8,8,8);
    m_checkWorkerBeforeUpgrade=new QCheckBox(t("Cek Worker sebelum Upgrade"));
    m_checkWorkerBeforeUpgrade->setObjectName("CheckWorkerBeforeUpgrade");
    m_checkWorkerBeforeUpgrade->setChecked(true);
    workerLayout->addWidget(m_checkWorkerBeforeUpgrade);
    workerLayout->addWidget(Studio::label(t("Jika aktif, baca jumlah Builder/Research sebelum upgrade. Jika nonaktif, lewati pemeriksaan Worker untuk Wall, Building, Hero, dan Troops."),"HintText",true));
    auto *workerHint=Studio::label(t("Pemeriksaan nonaktif: bot tidak memastikan Builder/Research tersedia. Validasi target dan pembayaran tetap berjalan."),"HintText",true);
    workerHint->setObjectName("WorkerBypassHint");
    workerLayout->addWidget(workerHint);
    workerHint->setVisible(false);
    connect(m_checkWorkerBeforeUpgrade,&QCheckBox::toggled,workerHint,[workerHint](bool enabled){workerHint->setVisible(!enabled);});
    workerLayout->addWidget(Studio::label(t("Pilih ikon stabil sebagai aset, lalu crop angka tersedia/total. Nilai 0 atau tidak jelas: lewati upgrade."),"HintText",true));
    for(const auto &key:QStringList{"builder","research"}) {
        auto *card=Studio::card();auto *v=Studio::cardLayout(card,8);
        TealGold::section(v,key=="builder"?"building":"troops",key=="builder"?t("Builder · Wall / Building / Hero"):t("Riset · Troops"));
        auto *combo=assetPicker(assets,{});combo->setObjectName("CounterAsset_"+key);m_counterAssets[key]=combo;v->addWidget(combo);
        auto *buttons=new QHBoxLayout;auto *region=Studio::action(t("Area angka"),Studio::Capture);auto *test=Studio::action(t("Tes indikator"),Studio::Test);buttons->addWidget(region);buttons->addWidget(test);buttons->addStretch();v->addLayout(buttons);
        auto *state=Studio::label({},"HintText",true);m_counterStatus[key]=state;v->addWidget(state);workerLayout->addWidget(card);
        connect(region,&QPushButton::clicked,this,[this,key]{selectCounterRegion(key);});connect(test,&QPushButton::clicked,this,[this,key]{testCounter(key);});
        connect(combo,qOverload<int>(&QComboBox::currentIndexChanged),this,[this,key](int){if(m_loading)return;auto c=m_draft.value(key).toObject();c["asset_id"]=m_counterAssets[key]->currentData().toString();c.remove("rect");m_draft[key]=c;m_counterStatus[key]->setText(t("Pilih ulang area angka."));});
    }
    workerLayout->addStretch();tabs->addTab(scrollPage(workers),t("Pekerja"));

    // Upgrade More: choose only the price digits. The region follows the
    // visually detected button, even if window/screen coordinates change.
    auto *more=new QWidget;
    auto *moreLayout=new QVBoxLayout(more);
    moreLayout->setContentsMargins(8,8,8,8);
    moreLayout->addWidget(Studio::label(
        t("Crop angka harga pada tombol. Area mengikuti posisi tombol; harga tidak jelas menghentikan upgrade."), "HintText", true));
    for (const QString &role : {QString("upgrade_gold"),QString("upgrade_elixir")}) {
        const QString kind=role=="upgrade_gold" ? "gold" : "elixir";
        auto *card=Studio::card();auto *v=Studio::cardLayout(card,8);
        v->addWidget(Studio::label(kind=="gold" ? "Gold" : "Elixir", kind=="gold"?"TgGoldLabel":"TgElixirLabel"));
        auto *buttons=new QHBoxLayout;
        auto *select=new QPushButton(t("Pilih area warna"));
        select->setObjectName("UpgradeMoreSelect_"+kind);
        auto *test=new QPushButton(t("Tes deteksi"));
        test->setObjectName("UpgradeMoreTest_"+kind);
        auto *reset=new QPushButton(t("Otomatis"));
        reset->setObjectName("UpgradeMoreReset_"+kind);
        buttons->addWidget(select);buttons->addWidget(test);buttons->addWidget(reset);
        buttons->addStretch();v->addLayout(buttons);
        auto *status=Studio::label({},"HintText",true);
        status->setObjectName("UpgradeMoreStatus_"+kind);
        m_upgradeMoreStatus[role]=status;v->addWidget(status);
        moreLayout->addWidget(card);
        connect(select,&QPushButton::clicked,this,[this,role]{selectUpgradeMoreArea(role);});
        connect(test,&QPushButton::clicked,this,[this,role]{testUpgradeMoreArea(role);});
        connect(reset,&QPushButton::clicked,this,[this,role]{resetUpgradeMoreArea(role);});
    }
    auto *advanced=new QCheckBox(t("Pengaturan warna"));advanced->setObjectName("PriceColorAdvanced");
    moreLayout->addWidget(advanced);
    auto *colors=new QWidget;colors->setObjectName("PriceColorSettings");auto *colorForm=new QFormLayout(colors);
    colorForm->setContentsMargins(0,0,0,0);colorForm->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    colorForm->setRowWrapPolicy(QFormLayout::WrapLongRows);
    for (const auto &setting:AutomationConfig::priceColorSettings()) {
        auto *n=new QDoubleSpinBox(this);n->setObjectName(QString("Policy_")+setting.key);
        n->setRange(setting.minimum,setting.maximum);n->setDecimals(setting.decimals);
        n->setSingleStep(setting.decimals?.1:1);m_numbers[setting.key]=n;colorForm->addRow(t(setting.label),n);
    }
    auto *resetColors=new QPushButton(t("Reset warna"));colorForm->addRow(resetColors);
    connect(resetColors,&QPushButton::clicked,this,[this]{for(const auto &setting:AutomationConfig::priceColorSettings())m_numbers[setting.key]->setValue(setting.initial);});
    moreLayout->addWidget(colors);colors->hide();connect(advanced,&QCheckBox::toggled,colors,&QWidget::setVisible);
    moreLayout->addStretch();
    auto *targets=new QWidget;auto *tv=new QVBoxLayout(targets);tv->setContentsMargins(8,8,8,8);
    m_category=new Studio::ComboBox;m_category->addItem("Building","building");m_category->addItem("Hero","hero");m_category->addItem("Troops","troops");tv->addWidget(m_category);
    tv->addWidget(Studio::label(t("Satu target = satu aset dan flow. Urutan baris menentukan prioritas. Semua langkah upgrade wajib berhasil."),"HintText",true));
    auto *tb=new QHBoxLayout;auto *add=Studio::action(t("Tambah target"),Studio::Plus,"PrimaryButton");auto *edit=Studio::action(t("Edit"),Studio::Settings);auto *up=new QPushButton("↑");auto *down=new QPushButton("↓");up->setFixedWidth(28);down->setFixedWidth(28);auto *remove=Studio::action(t("Hapus"),Studio::Trash,"DangerButton");
    add->setObjectName("UpgradeAddTarget");edit->setObjectName("UpgradeEditTarget");up->setObjectName("UpgradeTargetUp");down->setObjectName("UpgradeTargetDown");remove->setObjectName("UpgradeDeleteTarget");
    for(auto *b:{add,edit,up,down,remove})tb->addWidget(b);tb->addStretch();tv->addLayout(tb);
    m_targets=new QTreeWidget;m_targets->setObjectName("UpgradeTargets");m_targets->setRootIsDecorated(false);m_targets->setHeaderLabels({t("Target"),t("Status"),t("Langkah")});m_targets->header()->setSectionResizeMode(0,QHeaderView::Stretch);m_targets->header()->setSectionResizeMode(1,QHeaderView::ResizeToContents);m_targets->header()->setSectionResizeMode(2,QHeaderView::ResizeToContents);m_targets->setTextElideMode(Qt::ElideNone);m_targets->setWordWrap(true);tv->addWidget(m_targets,1);
    auto selected=[this]{return m_targets->indexOfTopLevelItem(m_targets->currentItem());};
    connect(add,&QPushButton::clicked,this,[this]{editTarget(-1);});connect(edit,&QPushButton::clicked,this,[this,selected]{if(selected()>=0)editTarget(selected());});
    connect(m_targets,&QTreeWidget::itemDoubleClicked,this,[this,selected]{if(selected()>=0)editTarget(selected());});
    connect(up,&QPushButton::clicked,this,[this]{moveTarget(-1);});connect(down,&QPushButton::clicked,this,[this]{moveTarget(1);});
    connect(remove,&QPushButton::clicked,this,[this,selected]{int i=selected();if(i<0)return;auto plans=m_draft.value("plans").toObject();auto a=plans.value(m_category->currentData().toString()).toArray();a.removeAt(i);plans[m_category->currentData().toString()]=a;m_draft["plans"]=plans;refreshTargets();});
    connect(m_category,qOverload<int>(&QComboBox::currentIndexChanged),this,[this](int){refreshTargets();});
    // MEmu native is the default. An opt-in Ctrl+Wheel path uses the
    // Windows host mouse at a screenshot-selected position (not ADB pinch).
    auto *zoom=new QWidget;auto *zv=new QVBoxLayout(zoom);
    zv->setContentsMargins(8,8,8,8);zv->setSpacing(8);
    zv->addWidget(Studio::label(t("Native MEmu: posisi bawaan. Ctrl + Wheel: titik dari screenshot, memakai mouse Windows. Custom Pinch: empat titik, perlu touchscreen Protocol B yang writable via ADB."),"HintText",true));
    m_autoZoom=new QCheckBox(t("Zoom otomatis sebelum Attack"));
    m_autoZoom->setObjectName("ZoomEnabled");zv->addWidget(m_autoZoom);
    auto *resetZoom=new QPushButton(t("Reset Zoom default"));
    resetZoom->setObjectName("ZoomResetDefault");
    zv->addWidget(resetZoom);
    m_zoomSummary=Studio::label({},"HintText",true);
    m_zoomSummary->setObjectName("ZoomSummary");zv->addWidget(m_zoomSummary);
    auto *zoomPanel = TealGold::card();
    auto *zoomFields = static_cast<QVBoxLayout *>(zoomPanel->layout());
    TealGold::section(zoomFields,"position",t("Zoom Out"));
    auto *zForm=new QFormLayout;
    zForm->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    zForm->setRowWrapPolicy(QFormLayout::WrapLongRows);
    m_zoomMethod=new Studio::ComboBox;
    m_zoomMethod->setObjectName("ZoomMethod");
    m_zoomMethod->addItem(t("MEmu Native (stabil, tanpa koordinat)"),"MEMU");
    m_zoomMethod->addItem(t("MEmu Ctrl+Wheel (koordinat custom)"),"MEMU_WHEEL");
    m_zoomMethod->addItem(t("Custom Pinch (2 jari, eksperimental)"),"CUSTOM_PINCH");
    auto *method = new QHBoxLayout;
    method->addWidget(Studio::label(t("Metode Zoom Out"),"FieldLabel"));
    method->addWidget(m_zoomMethod,1);
    zoomFields->addLayout(method);
    auto *zoomPointButton=new QPushButton(t("Capture CoC & pilih pusat zoom"));
    zoomPointButton->setObjectName("ZoomSelectPoint");
    auto *zoomTestButton=new QPushButton(t("Tes zoom 1 langkah"));
    zoomTestButton->setObjectName("ZoomTestOneStep");
    auto *zoomPointRow=new QHBoxLayout;
    zoomPointRow->addWidget(zoomPointButton);zoomPointRow->addWidget(zoomTestButton);
    auto *pinchButton=new QPushButton(t("Capture CoC & pilih 4 titik pinch"));
    pinchButton->setObjectName("ZoomSelectPinch");
    zoomPointRow->addWidget(pinchButton);
    pinchButton->hide();
    zv->addLayout(zoomPointRow);
    connect(m_zoomMethod,qOverload<int>(&QComboBox::currentIndexChanged),this,[this,zoomPointButton,zoomTestButton,pinchButton](int){
        const bool custom=m_zoomMethod->currentData().toString()=="MEMU_WHEEL";
        const bool pinch=m_zoomMethod->currentData().toString()=="CUSTOM_PINCH";
        zoomPointButton->setVisible(custom);zoomTestButton->setVisible(custom||pinch);pinchButton->setVisible(pinch);
        refreshZoomSummary();
    });
    connect(zoomPointButton,&QPushButton::clicked,this,[this]{
        if(m_running||!m_vision)return;
        QString error;const QImage image=m_vision->captureScreenshot(&error);
        if(image.isNull()) { QMessageBox::warning(this,t("Capture gagal"),error);return; }
        auto cfg=m_draft;
        cfg["zoom_center_x"]=m_numbers["zoom_center_x"]->value();
        cfg["zoom_center_y"]=m_numbers["zoom_center_y"]->value();
        ZoomCaptureDialog dialog(image,cfg,m_vision,this);
        if(dialog.exec()!=QDialog::Accepted)return;
        auto chosen=dialog.selectedConfig();
        m_numbers["zoom_center_x"]->setValue(chosen.value("zoom_center_x").toDouble());
        m_numbers["zoom_center_y"]->setValue(chosen.value("zoom_center_y").toDouble());
        m_zoomMethod->setCurrentIndex(m_zoomMethod->findData("MEMU_WHEEL"));
        refreshZoomSummary();
        m_status->setText(t("Titik zoom dipilih. Klik Simpan untuk semua profil."));
    });
    connect(pinchButton,&QPushButton::clicked,this,[this]{
        if(m_running||!m_vision)return;
        QString error;const QImage image=m_vision->captureScreenshot(&error);
        if(image.isNull()){QMessageBox::warning(this,t("Capture gagal"),error);return;}
        const auto chosen=m_vision->selectPoints(this,image,"Pinch: 1=A start, 2=A end, 3=B start, 4=B end",4,4);
        if(!chosen.accepted)return;
        QJsonArray points;
        for(const auto &p:chosen.points){points.append(double(p.x())/image.width());points.append(double(p.y())/image.height());}
        auto cfg=m_draft;cfg["zoom_pinch_points"]=points;
        if(!CustomPinch::points(cfg,image.size(),nullptr,&error)){QMessageBox::warning(this,t("Pinch invalid"),error);return;}
        m_draft["zoom_pinch_points"]=points;
        m_draft["zoom_pinch_width"]=image.width();m_draft["zoom_pinch_height"]=image.height();
        refreshZoomSummary();m_status->setText(t("Empat titik pinch dipilih. Tes satu langkah, lalu Simpan untuk semua profil."));
    });
    connect(zoomTestButton,&QPushButton::clicked,this,[this]{
        if(m_running)return;
        const auto method=m_zoomMethod->currentData().toString();
        if(method!="MEMU_WHEEL"&&method!="CUSTOM_PINCH")return;
        if(!m_vision) return;
        QString error;const QImage image=m_vision->captureScreenshot(&error);
        if(image.isNull()){QMessageBox::warning(this,t("Capture gagal"),error);return;}
        const auto profile=m_profiles->loadConfig();
        if(method=="CUSTOM_PINCH") {
            auto cfg=m_draft;
            for(const QString key : {QString("zoom_pinch_rotation"),QString("zoom_duration_ms"),QString("zoom_step_delay_ms"),QString("zoom_settle_ms")})cfg[key]=m_numbers[key]->value();
            ZoomStep::HostHooks hooks;
            hooks.stopped=[](){return false;};
            hooks.sleep=[](double seconds){QThread::msleep(static_cast<unsigned long>(std::max(0.0,seconds)*1000));return true;};
            hooks.log=[this](const QString &message){m_status->setText(message);};
            const bool ok=CustomPinch::run(profile.adbPath.trimmed().remove('"'),QString("127.0.0.1:%1").arg(profile.port),image.size(),cfg,1,hooks,&error);
            QMessageBox::information(this,t("Tes Pinch"),ok?t("Event dua jari terkirim. Periksa hasil zoom di CoC."):error);
            return;
        }
        const QString memuc=ZoomStep::findMemucExecutable(profile.adbPath);
        const int delta=profile.port-21503;
        if(memuc.isEmpty()||delta<0||delta%10!=0){
            QMessageBox::warning(this,t("Tes Zoom"),t("Instance MEmu tidak bisa ditentukan."));return;
        }
        auto cfg=m_draft;
        for(const QString key : {QString("zoom_center_x"),QString("zoom_center_y"),
                QString("zoom_step_delay_ms"),QString("zoom_settle_ms")})cfg[key]=m_numbers[key]->value();
        ZoomStep::HostHooks hooks;
        hooks.stopped=[](){return false;};
        hooks.sleep=[](double seconds){QThread::msleep(static_cast<unsigned long>(std::max(0.0,seconds)*1000));return true;};
        hooks.log=[this](const QString &text){m_status->setText(text);};
        const bool ok=ZoomStep::ctrlWheelZoom(memuc,delta/10,image.size(),cfg,1,hooks,&error);
        QMessageBox::information(this,t("Tes Zoom"),ok ?
            t("Ctrl+Wheel terkirim ke MEmu. Periksa apakah CoC benar-benar zoom out pada titik pilihan; ini belum verifikasi visual otomatis.") :
            t("Zoom custom tidak dikirim: ")+error);
    });
    zoomPointButton->setVisible(false);zoomTestButton->setVisible(false);

    auto *settings=new QWidget;auto *sv=new QVBoxLayout(settings);
    sv->setContentsMargins(8,8,8,8);
    const auto group = [sv](const QString &symbol,const QString &title) {
        auto *panel = TealGold::card();
        auto *body = static_cast<QVBoxLayout *>(panel->layout());
        TealGold::section(body,symbol,title);
        auto *form = new QFormLayout;
        form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
        form->setRowWrapPolicy(QFormLayout::WrapLongRows);
        form->setHorizontalSpacing(16);
        body->addLayout(form);
        sv->addWidget(panel);
        return form;
    };
    auto *restart = group("recovery",t("Pemulihan sesi"));
    auto *battle = group("timer",t("Waktu pertempuran"));
    auto *legacy = group("troops","Legacy Wave");
    auto *walls = group("wall",t("Wall dan resource"));
    m_resource=new Studio::ComboBox;m_resource->addItem("Gold","GOLD");m_resource->addItem("Elixir","ELIXIR");
    walls->addRow(t("Prioritas resource Wall"),m_resource);
    for(const auto &setting:AutomationConfig::numberSettings()) {
        auto *n=new QDoubleSpinBox(this);
        n->setObjectName(QString("Policy_")+setting.key);
        n->setRange(setting.minimum,setting.maximum);n->setDecimals(setting.decimals);
        n->setSingleStep(setting.decimals?0.1:1);m_numbers[setting.key]=n;
        const QString key=QString::fromLatin1(setting.key);
        if(key=="zoom_steps"||key=="zoom_step_delay_ms"||key=="zoom_settle_ms"||
           key=="zoom_center_x"||key=="zoom_center_y"||key=="zoom_duration_ms"||key=="zoom_pinch_rotation")
            zForm->addRow(t(setting.label),n);
        else if(!key.startsWith("zoom_")) {
            auto *form = battle;
            if (key.startsWith("wall_") || key=="upgrade_limit") form = walls;
            else if (key.contains("restart") || key=="cold_launch_wait") form = restart;
            else if (key.startsWith("legacy_wave_")) form = legacy;
            form->addRow(t(setting.label),n);
        } else {
            // Keep migration values without displaying orphaned inputs.
            n->hide();
        }
    }
    zoomFields->addLayout(zForm);zv->addWidget(zoomPanel);zv->addStretch();
    tabs->addTab(scrollPage(zoom),t("Zoom Out"));
    tabs->addTab(targets,t("Target"));
    connect(resetZoom,&QPushButton::clicked,this,[this]{
        if(m_running)return;
        for(const auto &setting:AutomationConfig::numberSettings())
            if(QString::fromLatin1(setting.key).startsWith("zoom_"))
                m_numbers[setting.key]->setValue(setting.initial);
        m_draft.remove("zoom_pinch_points");m_draft.remove("zoom_pinch_width");m_draft.remove("zoom_pinch_height");
        m_autoZoom->setChecked(true);
        m_zoomMethod->setCurrentIndex(m_zoomMethod->findData("MEMU"));
        refreshZoomSummary();
        save();
    });
    sv->addWidget(Studio::label(t("Urutan jenis upgrade"),"FieldLabel"));m_order=new QListWidget;
    m_order->setMaximumHeight(115);sv->addWidget(m_order);auto *ob=new QHBoxLayout;
    for(int delta:{-1,1}){auto *b=new QPushButton(delta<0?t("Naik"):t("Turun"));ob->addWidget(b);connect(b,&QPushButton::clicked,this,[this,delta]{int i=m_order->currentRow(),j=i+delta;if(i<0||j<0||j>=m_order->count())return;auto *item=m_order->takeItem(i);m_order->insertItem(j,item);m_order->setCurrentRow(j);});}
    ob->addStretch();sv->addLayout(ob);sv->addStretch();tabs->addTab(scrollPage(settings),t("Timing"));
    auto *events=new QWidget;auto *ev=new QVBoxLayout(events);ev->setContentsMargins(8,8,8,8);ev->addWidget(Studio::label(t("Flow setelah Return Home. Aktifkan Event di dashboard. Flow kosong berarti tanpa aksi."),"HintText",true));m_event=new AutomationStepsEditor(assets,vision,false);ev->addWidget(m_event,1);tabs->addTab(events,"Event");
    tabs->addTab(scrollPage(more),t("Upgrade More"));
    const QStringList icons = {"building","position","target","timer","event","wall"};
    tabs->setIconSize(QSize(13,13));
    for (int i=0; i<tabs->count(); ++i) tabs->setTabIcon(i,TealGold::icon(icons.at(i)));
    m_status=Studio::label({},"HintText",true);m_status->setObjectName("AutomationStatus");outer->addWidget(m_status);
    connect(saveButton,&QPushButton::clicked,this,[this]{save();});connect(profiles,&ProfileManager::activeProfileChanged,this,[this](const QString &){reload();});
    connect(tabs,&QTabWidget::currentChanged,this,[this](int){m_status->setText(t("GLOBAL · Berlaku untuk semua profil. Tekan Simpan untuk menerapkan."));});
    reload();UiLanguage::apply(this);
}
void AutomationPage::setRuntimeRunning(bool running){m_running=running;m_body->setEnabled(!running);findChild<QPushButton *>("AutomationSave")->setEnabled(!running);}
void AutomationPage::reload()
{
    if(m_running)return;m_loading=true;m_draft=m_profiles->loadToolsAutomation();
    for(auto it=m_numbers.begin();it!=m_numbers.end();++it)it.value()->setValue(m_draft.value(it.key()).toDouble());
    m_checkWorkerBeforeUpgrade->setChecked(m_draft.value("check_worker_before_upgrade").toBool(true));
    m_autoZoom->setChecked(m_draft.value("auto_zoom").toBool());
    m_zoomMethod->setCurrentIndex(std::max(0,m_zoomMethod->findData(m_draft.value("zoom_method").toString("MEMU"))));
    refreshZoomSummary();
    m_resource->setCurrentIndex(m_resource->findData(m_draft.value("wall_resource").toString()));
    for(auto it=m_counterAssets.begin();it!=m_counterAssets.end();++it){auto *c=it.value();const auto cfg=m_draft.value(it.key()).toObject();c->clear();c->addItem(t("Pilih aset"),QString());for(const auto &a:m_assets->assets())if(a.enabled)c->addItem(a.name,a.id);const auto id=cfg.value("asset_id").toString();if(!id.isEmpty()&&c->findData(id)<0)c->addItem(id+" (missing)",id);c->setCurrentIndex(std::max(0,c->findData(id)));m_counterStatus[it.key()]->setText(cfg.value("rect").toArray().size()==4?t("Area angka tersimpan."):t("Area angka belum diset."));}
    m_order->clear();for(const auto &k:AutomationConfig::upgradeOrder(m_draft))m_order->addItem(k);
    refreshUpgradeMoreStatuses();
    m_event->setSteps(m_draft.value("event_steps").toArray());refreshTargets();m_status->setText(t("GLOBAL · Berlaku untuk semua profil. Tekan Simpan untuk menerapkan."));m_loading=false;
}
bool AutomationPage::save()
{
    if(m_running)return false;
    for(auto it=m_numbers.begin();it!=m_numbers.end();++it)m_draft[it.key()]=it.value()->value();
    if(m_draft.value("rest_max").toDouble()<m_draft.value("rest_min").toDouble()){m_status->setText(t("Istirahat maksimum harus >= minimum."));return false;}
    m_draft["check_worker_before_upgrade"]=m_checkWorkerBeforeUpgrade->isChecked();
    m_draft["auto_zoom"]=m_autoZoom->isChecked();
    m_draft["zoom_method"]=m_zoomMethod->currentData().toString();
    if(m_draft.value("zoom_method").toString()=="CUSTOM_PINCH") {
        QString error;
        const QSize size(m_draft.value("zoom_pinch_width").toInt(),m_draft.value("zoom_pinch_height").toInt());
        if(!CustomPinch::points(m_draft,size,nullptr,&error)){m_status->setText(error);return false;}
    }
    m_draft["wall_resource"]=m_resource->currentData().toString();
    const auto builder=counter("builder").value("asset_id").toString();
    if(m_checkWorkerBeforeUpgrade->isChecked()&&!builder.isEmpty()&&builder==counter("research").value("asset_id").toString()){m_status->setText(t("Indikator builder dan riset harus memakai aset berbeda."));return false;}
    // Commit the selectors explicitly. The Worker counter used by the runtime
    // must never depend on a combo-box change signal having fired earlier.
    m_draft["builder"]=counter("builder");
    m_draft["research"]=counter("research");
    m_draft["event_steps"]=m_event->steps();QString error;
    if(!AutomationConfig::validateSteps(m_event->steps(),false,&error)){m_status->setText(error);return false;}
    const auto plans=m_draft.value("plans").toObject();for(auto it=plans.begin();it!=plans.end();++it)for(const auto &v:it.value().toArray())if(!AutomationConfig::validateSteps(v.toObject().value("steps").toArray(),true,&error)){m_status->setText(error);return false;}
    QJsonArray order;for(int i=0;i<m_order->count();++i)order.append(m_order->item(i)->text());m_draft["upgrade_order"]=order;
    const QJsonObject normalized = AutomationConfig::normalized(m_draft);
    const bool saved = m_profiles->saveToolsAutomation(normalized);
    const QJsonObject persisted = m_profiles->loadToolsAutomation();
    const bool ok = saved && persisted == normalized;
    m_status->setText(ok?t("Tersimpan."):t("Gagal menyimpan konfigurasi pekerja."));
    return ok;
}
void AutomationPage::refreshZoomSummary()
{
    if(!m_zoomSummary)return;
    if(m_zoomMethod && m_zoomMethod->currentData().toString()=="MEMU_WHEEL") {
        const double x=m_numbers.value("zoom_center_x")?m_numbers.value("zoom_center_x")->value():50;
        const double y=m_numbers.value("zoom_center_y")?m_numbers.value("zoom_center_y")->value():50;
        m_zoomSummary->setText(t("Custom Ctrl+Wheel: ")+QString("X=%1%, Y=%2%. Fokus MEmu & kursor digunakan sementara; uji sebelum otomatis.").arg(x).arg(y));
    }else if(m_zoomMethod && m_zoomMethod->currentData().toString()=="CUSTOM_PINCH") {
        const auto a=m_draft.value("zoom_pinch_points").toArray();
        if(a.size()!=8)m_zoomSummary->setText(t("Custom Pinch: pilih 4 titik dahulu. Perlu touchscreen Protocol B yang writable lewat ADB."));
        else m_zoomSummary->setText(QString("Custom Pinch: A (%1%,%2%) -> (%3%,%4%); B (%5%,%6%) -> (%7%,%8%). Tes sebelum otomatis.")
            .arg(a[0].toDouble()*100,0,'f',1).arg(a[1].toDouble()*100,0,'f',1).arg(a[2].toDouble()*100,0,'f',1).arg(a[3].toDouble()*100,0,'f',1)
            .arg(a[4].toDouble()*100,0,'f',1).arg(a[5].toDouble()*100,0,'f',1).arg(a[6].toDouble()*100,0,'f',1).arg(a[7].toDouble()*100,0,'f',1));
    }else m_zoomSummary->setText(t("Mode native MEmu: posisi mengikuti bawaan emulator."));
}
QJsonObject AutomationPage::counter(const QString &key) const {auto c=m_draft.value(key).toObject();c["asset_id"]=m_counterAssets[key]->currentData().toString();return c;}
void AutomationPage::selectCounterRegion(const QString &key)
{
    if(m_running)return;auto cfg=counter(key);QString error;const auto image=m_vision->captureScreenshot(&error);if(image.isNull()){m_counterStatus[key]->setText(error);return;}
    const auto match=m_vision->detectAssetOnImage(cfg.value("asset_id").toString(),image,&error);if(!match.found){m_counterStatus[key]->setText(t("Indikator tidak ditemukan. Pilih aset yang terlihat."));return;}
    const auto crop=m_vision->selectCrop(this,image,t("Crop angka tersedia/total"));if(!crop.accepted)return;const auto r=crop.selection;
    cfg["rect"]=QJsonArray{double(r.x()-match.x)/image.width(),double(r.y()-match.y)/image.height(),double(r.width())/image.width(),double(r.height())/image.height()};
    // SAVE CROP must save the worker configuration, not just update an
    // in-memory draft. Keep other unsaved Automation settings untouched.
    QJsonObject automation=m_profiles->loadToolsAutomation();
    automation[key]=cfg;
    if(!m_profiles->saveToolsAutomation(automation)
        ||m_profiles->loadToolsAutomation().value(key).toObject()!=cfg){
        m_counterStatus[key]->setText(t("Gagal menyimpan konfigurasi pekerja."));
        return;
    }
    m_draft[key]=cfg;
    m_counterStatus[key]->setText(t("Area angka tersimpan global untuk semua profil."));
}
void AutomationPage::testCounter(const QString &key)
{
    if(m_running)return;QString error;const auto image=m_vision->captureScreenshot(&error);const auto result=WorkerReader::read(counter(key),image,m_assets,m_vision,m_ocr);
    m_counterStatus[key]->setText(result.valid()?QString("%1/%2 · %3").arg(result.available).arg(result.total).arg(result.ready()?t("Siap"):t("Tidak tersedia")):UiLanguage::translate(result.error));
}
void AutomationPage::refreshUpgradeMoreStatuses()
{
    for (auto it=m_upgradeMoreStatus.begin();it!=m_upgradeMoreStatus.end();++it) {
        const auto rect=AutomationConfig::upgradeMoreCostRect(m_draft,it.key());
        it.value()->setText(rect.isEmpty()
            ? t("Mode otomatis (default).")
            : t("Area manual global tersimpan. Tekan Simpan untuk menerapkan."));
    }
}

void AutomationPage::resetUpgradeMoreArea(const QString &role)
{
    if (m_running) return;
    m_draft.remove(AutomationConfig::upgradeMoreCostKey(role));
    refreshUpgradeMoreStatuses();
}

void AutomationPage::selectUpgradeMoreArea(const QString &role)
{
    if (m_running) return;
    QString error;
    const QImage screen=m_vision->captureScreenshot(&error);
    if (screen.isNull()) {
        m_upgradeMoreStatus[role]->setText(error.isEmpty()
            ? t("Screenshot gagal.") : error);
        return;
    }
    // Locate the button independently of whether its price is readable.
    const auto match=m_vision->detectUpgradeMoreResourceState(role,screen);
    if (!match.found || match.buttonRect.isEmpty()) {
        m_upgradeMoreStatus[role]->setText(
            t("Tombol resource tidak ditemukan. Buka menu Upgrade More di game."));
        return;
    }
    const auto crop=m_vision->selectCrop(this,screen,t("Pilih hanya angka harga Gold/Elixir"));
    if (!crop.accepted) return;
    const QRect selection=crop.selection;
    if (selection.width()<4 || selection.height()<4 ||
        !match.buttonRect.contains(selection)) {
        m_upgradeMoreStatus[role]->setText(
            t("Area harus berada sepenuhnya di dalam tombol yang terdeteksi."));
        return;
    }
    const QRect button=match.buttonRect;
    const QJsonArray rect{
        double(selection.x()-button.x())/button.width(),
        double(selection.y()-button.y())/button.height(),
        double(selection.width())/button.width(),
        double(selection.height())/button.height()
    };
    if (!AutomationConfig::validUpgradeMoreCostRect(rect)) {
        m_upgradeMoreStatus[role]->setText(t("Area warna tidak valid."));
        return;
    }
    QJsonObject colors=m_draft;for(auto it=m_numbers.begin();it!=m_numbers.end();++it)colors[it.key()]=it.value()->value();
    const auto checked=m_vision->detectUpgradeMoreResourceState(role,screen,nullptr,rect,colors);
    if (!checked.readable()) {
        m_upgradeMoreStatus[role]->setText(t(
            "Area tidak memiliki angka warna merah/putih yang terbaca. Pilih ulang area harga."));
        return;
    }
    m_draft[AutomationConfig::upgradeMoreCostKey(role)]=rect;
    m_upgradeMoreStatus[role]->setText(QString("%1 · red=%2 · %3")
        .arg(checked.state)
        .arg(checked.redRatio,0,'f',3)
        .arg(t("Area tersimpan dalam draft. Tekan Simpan.")));
}

void AutomationPage::testUpgradeMoreArea(const QString &role)
{
    if (m_running) return;
    QString error;
    const QImage screen=m_vision->captureScreenshot(&error);
    if (screen.isNull()) {
        m_upgradeMoreStatus[role]->setText(error.isEmpty()
            ? t("Screenshot gagal.") : error);
        return;
    }
    const auto rect=AutomationConfig::upgradeMoreCostRect(m_draft,role);
    QJsonObject colors=m_draft;for(auto it=m_numbers.begin();it!=m_numbers.end();++it)colors[it.key()]=it.value()->value();
    const auto match=m_vision->detectUpgradeMoreResourceState(role,screen,nullptr,rect,colors);
    m_upgradeMoreStatus[role]->setText(!match.found
        ? t("Deteksi gagal. Pastikan tombol dan area harga terlihat di Upgrade More.")
        : QString("%1 · %2 · red=%3 · white=%4 · ROI=(%5,%6,%7,%8)")
            .arg(rect.isEmpty()?t("AUTO"):t("MANUAL"))
            .arg(match.state)
            .arg(match.redRatio,0,'f',3)
            .arg(match.whiteRatio,0,'f',3)
            .arg(match.costRect.x()).arg(match.costRect.y())
            .arg(match.costRect.width()).arg(match.costRect.height()));
    if (!match.found) return;
    QDialog dialog(this);dialog.setObjectName("UpgradePricePreview");dialog.setWindowTitle(t("Tes area harga"));
    auto *layout=new QVBoxLayout(&dialog);
    TealGold::dialogHeader(&dialog,layout,"target");
    layout->addWidget(Studio::label(m_upgradeMoreStatus[role]->text(),"HintText",true));
    QImage button=screen.copy(match.buttonRect);
    {QPainter painter(&button);painter.setPen(QPen(QColor("#00c398"),2));
        painter.drawRect(match.costRect.translated(-match.buttonRect.topLeft()).adjusted(0,0,-1,-1));}
    auto *buttonView=new QLabel;buttonView->setAlignment(Qt::AlignCenter);
    buttonView->setPixmap(QPixmap::fromImage(button.scaled(280,220,Qt::KeepAspectRatio,Qt::FastTransformation)));
    layout->addWidget(buttonView);
    auto *priceView=new QLabel;priceView->setAlignment(Qt::AlignCenter);
    priceView->setPixmap(QPixmap::fromImage(screen.copy(match.costRect).scaled(320,100,Qt::KeepAspectRatio,Qt::FastTransformation)));
    layout->addWidget(priceView);
    layout->addWidget(Studio::label(t("Kotak hijau = area harga yang dibaca. UNKNOWN menghentikan upgrade."),"HintText",true));
    auto *close=new QDialogButtonBox(QDialogButtonBox::Close);layout->addWidget(close);
    connect(close,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);dialog.resize(390,400);UiLanguage::apply(&dialog);dialog.exec();

}

void AutomationPage::refreshTargets()
{
    m_targets->clear();const auto targets=m_draft.value("plans").toObject().value(m_category->currentData().toString()).toArray();
    for(const auto &v:targets){auto r=v.toObject();const auto id=r.value("asset_id").toString();const auto *a=m_assets->findById(id);auto *item=new QTreeWidgetItem(m_targets,{r.value("name").toString(a?a->name:id),r.value("enabled").toBool(true)?t("Aktif"):t("Nonaktif"),QString::number(r.value("steps").toArray().size())});item->setToolTip(0,a?a->name:id);}
}
void AutomationPage::editTarget(int index)
{
    if(m_running)return;const auto key=m_category->currentData().toString();auto plans=m_draft.value("plans").toObject();auto targets=plans.value(key).toArray();
    auto target=index<0?QJsonObject{{"enabled",true},{"steps",AutomationConfig::defaultUpgradeSteps()}}:targets[index].toObject();
    QDialog dialog(this);dialog.setObjectName("UpgradeTargetDialog");dialog.setWindowTitle(t("Target upgrade"));dialog.resize(560,490);
    auto *v=new QVBoxLayout(&dialog);
    TealGold::dialogHeader(&dialog,v,"target");
    auto *form=new QFormLayout;
    auto *name=new QLineEdit(target.value("name").toString());auto *asset=assetPicker(m_assets,target.value("asset_id").toString());auto *enabled=new QCheckBox(t("Aktif"));enabled->setChecked(target.value("enabled").toBool(true));form->addRow(t("Nama"),name);form->addRow(t("Aset target"),asset);form->addRow(enabled);v->addLayout(form);
    v->addWidget(Studio::label(t("CHECK_WORKER sebelum SELECT_TARGET. VERIFY_STARTED memakai indikator baru setelah konfirmasi, bukan tombol upgrade."),"HintText",true));
    auto *steps=new AutomationStepsEditor(m_assets,m_vision,true);steps->setSteps(target.value("steps").toArray());v->addWidget(steps,1);
    auto *error=Studio::label({},"HintText",true);v->addWidget(error);auto *buttons=new QDialogButtonBox(QDialogButtonBox::Save|QDialogButtonBox::Cancel);v->addWidget(buttons);
    connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);connect(buttons,&QDialogButtonBox::accepted,&dialog,[&]{QString message;if(asset->currentData().toString().isEmpty()){error->setText(t("Pilih aset target."));return;}if(!AutomationConfig::validateSteps(steps->steps(),true,&message)){error->setText(message);return;}dialog.accept();});UiLanguage::apply(&dialog);
    if(dialog.exec()!=QDialog::Accepted)return;target["name"]=name->text().trimmed().isEmpty()?asset->currentText():name->text().trimmed();target["asset_id"]=asset->currentData().toString();target["enabled"]=enabled->isChecked();target["steps"]=steps->steps();
    if(index<0)targets.append(target);else targets.replace(index,target);plans[key]=targets;m_draft["plans"]=plans;refreshTargets();m_status->setText(t("Draft diperbarui. Tekan Simpan."));
}
void AutomationPage::moveTarget(int delta)
{
    const auto key=m_category->currentData().toString();auto plans=m_draft.value("plans").toObject();auto a=plans.value(key).toArray();int i=m_targets->indexOfTopLevelItem(m_targets->currentItem()),j=i+delta;
    if(i<0||j<0||j>=a.size())return;const QJsonValue old=a[i];a.replace(i,a[j]);a.replace(j,old);plans[key]=a;m_draft["plans"]=plans;refreshTargets();m_targets->setCurrentItem(m_targets->topLevelItem(j));
}
