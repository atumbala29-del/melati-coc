#include "../src/core/AutomationConfig.h"
#include "../src/core/BattleEngine.h"
#include "../src/core/ZoomStep.h"
#include "../src/core/CustomPinch.h"
#include "../src/core/UpgradeRunner.h"
#include "../src/core/WorkerReader.h"
#include "../src/core/ProfileManager.h"
#include "../src/core/AssetLibrary.h"
#include "../src/core/VisionEngine.h"
#include "../src/core/OcrEngine.h"
#include "../src/core/WallFlowStore.h"
#include "../src/pages/AutomationPage.h"
#include "../src/pages/DashboardPage.h"
#include "../src/pages/LineupPage.h"
#include "../src/pages/ConfigPage.h"
#include "../src/widgets/ToggleSwitch.h"
#include "../src/widgets/AutomationStepsEditor.h"
#include "../src/MainWindow.h"
#include "../src/Theme.h"
#include "../src/themes/TealGold.h"
#include "../src/UiLanguage.h"
#include <QApplication>
#include <QButtonGroup>
#include <QCheckBox>
#include <QPlainTextEdit>
#include <QSpinBox>
#include <QStackedWidget>
#include <QToolButton>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDialog>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFile>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <QTreeWidget>
#include <iostream>
#include <stdexcept>

int checks=0;
void check(bool value,const char *name){++checks;if(!value)throw std::runtime_error(name);}
template<class T>T *child(QObject *parent,const char *name){auto *p=parent->findChild<T *>(name);if(!p)throw std::runtime_error(name);return p;}
QJsonObject targetFixture(const QString &id="target") {
    return {{"asset_id",id},{"name","Fixture"},{"enabled",true},{"steps",QJsonArray{
        QJsonObject{{"action","CHECK_WORKER"}},QJsonObject{{"action","SELECT_TARGET"}},
        QJsonObject{{"action","CLICK_ASSET"},{"asset_id","upgrade"}},
        QJsonObject{{"action","CONFIRM_UPGRADE"},{"asset_id","confirm"}},
        QJsonObject{{"action","VERIFY_STARTED"},{"asset_id","busy"},{"value",5}},
        QJsonObject{{"action","ADB_BACK"}}}}};
}
struct Fake {
    UpgradeRunner::Hooks hooks;QStringList clicks,navigation;WorkerCount count=AutomationConfig::parseWorkerCount("1/6");
    QString missing,failClick;bool stop=false,initialBusy=false,verified=true,captureOk=true;int workerReads=0;
    Fake(){
        hooks.stopped=[this]{return stop;};hooks.assetExists=[this](const QString &id){return id!=missing;};
        hooks.worker=[this]{++workerReads;return count;};
        hooks.click=[this](const QString &id){clicks<<id;return id!=failClick;};
        hooks.navigation=[this](const QJsonObject &s){navigation<<s.value("action").toString();return true;};
        hooks.visible=[this](const QString &,double wait)->std::optional<bool>{if(!captureOk)return std::nullopt;return wait==0?initialBusy:verified;};
    }
};
// Use this test executable as a local command sink. No emulator or real ADB
// connection is needed. The engine still executes the normal gesture paths.
struct HeroSkillTimingFixture {
    static void run()
    {
        ConfigData config;
        config.adbPath = QCoreApplication::applicationFilePath();
        config.port = 21503;
        LineupItem king, queen, spell;
        king.assetId = "Barbarian";
        king.type = "HERO";
        king.heroSkillAfterSpells = 1;
        king.heroSkillClicks = 3;
        king.heroSkillDelaySeconds = 10.0;
        queen.assetId = "Queen";
        queen.type = "HERO";
        queen.heroSkillClicks = 2;
        queen.heroSkillDelaySeconds = 0.1;
        spell.assetId = "spell";
        spell.type = "SPELL";
        spell.qty = 3;
        spell.spellDelaySeconds = 0.0;

        ProfileManager profiles;
        profiles.setSessionOverride(config,{}, {king,queen,spell});
        std::atomic_bool stop{false};
        QStringList events;
        BattleEngine engine(&profiles,nullptr,nullptr,&stop,[&](const QString &line) {
            if (line.contains("[SPELL COUNT]")) events << "spell";
            if (line.contains("] click ")) events << (line.contains("Barbarian") ? "king" : "queen");
        },{});
        engine.m_battleRunning = true;
        engine.m_lineupPositions = {{0,{130,810}},{1,{200,810}},{2,{260,810}}};
        engine.resetHeroSkillTriggers();
        check(engine.deploySpellPacedAtomic(2,3),"legacy row finishes with repeats pending");
        check(events == QStringList{"spell","king","spell","spell"},
              "the second and third spells do not wait for two ten-second intervals");
        check(engine.m_pendingHeroSkills.size()==1 && engine.m_pendingHeroSkills.first().intervalMs==10000,
              "one queue entry retains the configured ten seconds");
        check(engine.activateFlowHero("Barbarian") && events.size()==4,
              "a flow step does not duplicate an after-spell trigger");
        check(engine.activateFlowHero("Queen") && engine.battleSleepInterruptible(.35),
              "a second hero can activate and repeat during a flow wait");
        check(events.mid(4)==QStringList{"queen","queen"} && engine.m_pendingHeroSkills.size()==1,
              "the shorter interval runs independently of the first hero");

        // Simulate a slow gesture spanning multiple deadlines without sleeping 20s.
        engine.m_pendingHeroSkills.first().nextMs = -20000;
        check(engine.dispatchHeroRepeats() && engine.dispatchHeroRepeats() &&
              events.size()==7 && events.last()=="king" && engine.m_pendingHeroSkills.size()==1 &&
              engine.m_pendingHeroSkills.first().nextMs>=10000,
              "late service sends one tap and starts a fresh interval without a burst");
        engine.m_pendingHeroSkills.first().nextMs = 0;
        check(engine.dispatchHeroRepeats() && engine.m_pendingHeroSkills.isEmpty() &&
              events.count("king")==3, "three successful taps finish the sequence");

        engine.resetHeroSkillTriggers();
        events.clear();
        check(engine.deployFlowItem("spell",2,"BASE_CENTER") &&
              events==QStringList{"spell","king","spell"}, "base-center flow continues immediately");
        stop = true;
        check(!engine.dispatchHeroRepeats() && engine.m_pendingHeroSkills.isEmpty() && events.size()==3,
              "STOP discards pending taps");
        stop = false;
        engine.resetHeroSkillTriggers();
        events.clear();
        check(engine.deployFlowSpell(2,2) && events==QStringList{"spell","king","spell"},
              "path-center flow continues immediately");
        engine.resetHeroSkillTriggers();
        check(engine.m_pendingHeroSkills.isEmpty() && engine.m_heroSkillsActivated.isEmpty() &&
              engine.m_spellDropCount==0, "new battle clears triggers and previous repeats");

        king.heroSkillAfterSpells = 0;
        king.heroSkillDelaySeconds = 0;
        queen.heroSkillClicks = 1;
        profiles.setSessionOverride(config,{}, {king,queen,spell});
        events.clear();
        check(engine.activateHeroNow("Barbarian","LEGACY TIMER") &&
              engine.activateFlowHero("Queen") && engine.battleSleepInterruptible(.15) &&
              events.count("king")==3 && events.count("queen")==1 && engine.m_pendingHeroSkills.isEmpty(),
              "zero-delay repeats and single-click heroes remain bounded");

        engine.resetHeroSkillTriggers();
        events.clear();
        check(engine.activateFlowHero("Barbarian"),"first tap accepted before simulated ADB failure");
        config.port = 21504;
        profiles.setSessionOverride(config,{}, {king,queen,spell});
        check(engine.dispatchHeroRepeats() && engine.m_pendingHeroSkills.isEmpty() &&
              engine.activateFlowHero("Barbarian") && events.size()==1,
              "failed repeat is cancelled without replaying the first tap");
    }
};

void coreTests()
{
    for(const auto &v:QStringList{"6/6","1/6","2/5","5/5","1/1"," 2 / 6 \n"})check(AutomationConfig::parseWorkerCount(v).ready(),"positive available count accepted");
    for(const auto &v:QStringList{"0/5","0/6","0/1"}){auto c=AutomationConfig::parseWorkerCount(v);check(c.valid()&&!c.ready(),"zero count never permits upgrade");}
    for(const auto &v:QStringList{"","6","0","/6","6/","6/0","7/6","1/6 2/5","1/O","1|6","x1/6","-1/6","0/0","6/6x"})check(!AutomationConfig::parseWorkerCount(v).valid(),"malformed counter fails closed");
    check(AutomationConfig::agreeWorkerCounts("1/6","1 / 6").ready(),"same-frame OCR agreement accepted");
    check(!AutomationConfig::agreeWorkerCounts("1/6","0/6").ready(),"OCR disagreement fails closed");
    check(!AutomationConfig::agreeWorkerCounts("1/6","").ready(),"partial OCR result fails closed");
    QJsonObject counter{{"rect",QJsonArray{.1,0,.2,.1}}};
    check(AutomationConfig::counterRect(counter,{100,100},{1000,500})==QRect(200,100,200,50),"counter region follows anchor");
    check(AutomationConfig::counterRect(counter,{200,200},{2000,1000})==QRect(400,200,400,100),"counter region scales with resolution");
    check(AutomationConfig::counterRect(counter,{950,100},{1000,500}).isEmpty(),"clipped counter rejected");
    check(AutomationConfig::counterRect({}, {},{1000,500}).isEmpty(),"missing region rejected");
    auto defaults=AutomationConfig::normalized({});check(defaults["max_restarts"]==3&&defaults["auto_zoom"]==true,"bounded migration defaults");
    check(AutomationConfig::normalized({{"event_steps",QJsonArray{}}})["event_steps"].toArray().isEmpty(),"explicit empty Event stays disabled");
    check(AutomationConfig::normalized({{"future","preserved"}})["future"]=="preserved","unknown settings retained");
    check(AutomationConfig::normalized({}).value("check_worker_before_upgrade").toBool(),
          "legacy profiles default to Worker check enabled");
    check(!AutomationConfig::normalized({{"check_worker_before_upgrade",false}}).value("check_worker_before_upgrade").toBool(true),
          "disabled Worker check survives normalization");
    check(AutomationConfig::number({{"max_restarts",999}},"max_restarts")==20,"restart cap validated");
    for(int i=0;i<3;++i)check(AutomationConfig::restartAllowed(i,3),"restart allowed within session budget");
    check(!AutomationConfig::restartAllowed(3,3)&&!AutomationConfig::restartAllowed(0,0),"restart budget exhausted and zero disables");
    check(AutomationConfig::upgradeOrder({{"upgrade_order",QJsonArray{"hero","hero","unknown","troops"}}})==QStringList{"hero","troops","building","wall"},"priority order normalized without duplicates");
    check(AutomationConfig::number({},"wall_check_attacks")==1,"existing profiles preserve check-every-attack timing");
    check(AutomationConfig::number({},"legacy_wave_select_ms")==250,"legacy wave selector delay has safe default");
    check(AutomationConfig::number({},"legacy_wave_drop_ms")==160,"legacy wave drop delay has safe default");
    check(AutomationConfig::number({},"legacy_wave_group_ms")==300,"legacy wave group pause has safe default");
    check(AutomationConfig::number({},"legacy_wave_group_size")==4,"legacy wave group has bounded default");
    check(AutomationConfig::number({{"legacy_wave_group_size",99}},"legacy_wave_group_size")==6,
          "legacy wave batch size capped to six drops");
    check(AutomationConfig::normalized({{"legacy_wave_drop_ms",250}}).value("legacy_wave_drop_ms").toInt()==250,
          "legacy wave custom delay survives profile normalization");
    const auto singleWallMigrated = AutomationConfig::normalized({{"wall_consecutive",8},{"wall_cycles",10}});
    check(!singleWallMigrated.contains("wall_consecutive") && singleWallMigrated.value("wall_cycles").toInt()==2,
        "retired Single Wall policy removed and Upgrade More cycle limit normalized");
    check(AutomationConfig::wallCheckDue(0,0,false,5),"first Home check runs immediately");
    for(int attacks=0;attacks<5;++attacks)
        check(!AutomationConfig::wallCheckDue(attacks,0,true,5),"wall OCR skipped until chosen interval");
    check(AutomationConfig::wallCheckDue(5,0,true,5),"wall OCR runs after fifth completed battle");
    check(!AutomationConfig::wallCheckDue(9,5,true,5)
        &&AutomationConfig::wallCheckDue(10,5,true,5),"wall schedule repeats at 10 successful attacks");
    check(AutomationConfig::chooseUnusedResource(true,true,false,false,false)=="GOLD", "Gold priority first");
    check(AutomationConfig::chooseUnusedResource(true,true,true,false,false)=="ELIXIR", "spent Gold is never selected again");
    check(AutomationConfig::chooseUnusedResource(true,true,true,true,false).isEmpty(),"both spent means finish Wall flow");
    check(AutomationConfig::chooseUnusedResource(true,false,true,false,false).isEmpty(),"red Elixir after spent Gold means farm");
    check(AutomationConfig::chooseUnusedResource(true,true,false,false,true)=="ELIXIR", "Elixir priority first");
    check(AutomationConfig::chooseUnusedResource(false,true,false,false,false)=="ELIXIR",
          "red Gold price with white Elixir price purchases Elixir on red Add Wall");
    check(AutomationConfig::chooseUnusedResource(true,false,false,false,false)=="GOLD",
          "white Gold price with red Elixir price purchases Gold on red Add Wall");
    int selected=AutomationConfig::wallSelectionAfterAction(0,"UPGRADE_MORE");
    check(selected==1,"Upgrade More starts at 1 Wall");
    selected=AutomationConfig::wallSelectionAfterAction(selected,"ADD_WALL");
    selected=AutomationConfig::wallSelectionAfterAction(selected,"ADD_WALL");
    check(selected==3,"two Add clicks select three Walls");
    selected=AutomationConfig::wallSelectionAfterAction(selected,"REMOVE_WALL");
    check(selected==2,"Remove Wall subtracts one");
    selected=AutomationConfig::wallSelectionAfterAction(selected,"REMOVE_WALL");
    selected=AutomationConfig::wallSelectionAfterAction(selected,"REMOVE_WALL");
    check(selected==1,"Wall selection cannot become zero through Remove");
    const auto zoom=AutomationConfig::normalized({{"zoom_method","ADB_PINCH"},{"zoom_center_x",63},{"zoom_center_y",40}});
    check(zoom["zoom_method"]=="MEMU","old pinch profile automatically migrates to native MEmu");
    check(AutomationConfig::normalized({{"zoom_method","unsupported"}})["zoom_method"]=="MEMU","unknown zoom method stays native MEmu");
    check(AutomationConfig::normalized({{"zoom_method","MEMU_WHEEL"},
          {"zoom_center_x",72},{"zoom_center_y",43}}).value("zoom_method").toString()=="MEMU_WHEEL",
          "opt-in MEmu Ctrl+Wheel survives normalization");
    check(AutomationConfig::number({{"zoom_center_x",72}},"zoom_center_x")==72,
          "custom zoom center persists as percentage");
    check(ZoomStep::validateCenter({{"zoom_center_x",72},{"zoom_center_y",43}}, {1280,720}),
          "custom zoom point validates in 1280x720 screenshot");
    check(!ZoomStep::validateCenter({{"zoom_center_x",100},{"zoom_center_y",43}}, {1280,720}),
          "zoom center beyond 95 percent fails closed");

    const QJsonObject pinch={{"zoom_method","CUSTOM_PINCH"},{"zoom_pinch_points",QJsonArray{.18,.5,.42,.5,.82,.5,.58,.5}}};
    check(AutomationConfig::normalized(pinch).value("zoom_method").toString()=="CUSTOM_PINCH","custom pinch survives normalization");
    QVector<QPointF> pinchPoints;
    check(CustomPinch::points(pinch,QSize(1280,720),&pinchPoints),"inward pinch accepts two separate paths");
    check(!CustomPinch::points({{"zoom_pinch_points",QJsonArray{.18,.5,.82,.5,.82,.5,.18,.5}}},QSize(1280,720)),"crossing pinch rejected");
    const QString deviceFixture=QStringLiteral("add device 1: /dev/input/event3\n ABS_MT_SLOT : value 0, min 0, max 9\n ABS_MT_POSITION_X : value 0, min 0, max 1279\n ABS_MT_POSITION_Y : value 0, min 0, max 719\n ABS_MT_TRACKING_ID : value 0, min 0, max 65535\n INPUT_PROP_DIRECT\n");
    const auto pinchDevices=CustomPinch::devices(deviceFixture);
    check(pinchDevices.size()==1,"detect one direct Protocol B device");
    if(pinchDevices.size()==1 && pinchPoints.size()==4) {
        const auto script=CustomPinch::script(pinchDevices.first(),pinchPoints,0,500);
        check(script.contains("sendevent /dev/input/event3 3 57 1") && script.contains("sendevent /dev/input/event3 3 57 2") && script.contains("MELATI_PINCH_OK"),"pinch script emits both contacts and completion marker");
    }
    check(CustomPinch::devices(deviceFixture+deviceFixture).size()==2,"ambiguous devices detected for fail-closed runtime");

    QString error;auto target=targetFixture();check(AutomationConfig::validateSteps(target["steps"].toArray(),true,&error),"complete upgrade flow valid");
    for(int remove:{0,1,3,4}){auto a=target["steps"].toArray();a.removeAt(remove);check(!AutomationConfig::validateSteps(a,true,&error),"mandatory worker/select/confirm/verify cannot be omitted");}
    {auto a=target["steps"].toArray();auto s=a[3].toObject();s["optional"]=true;a[3]=s;check(!AutomationConfig::validateSteps(a,true),"upgrade cannot skip required step");}
    {auto a=target["steps"].toArray();a.insert(4,QJsonObject{{"action","CONFIRM_UPGRADE"},{"asset_id","confirm"}});check(!AutomationConfig::validateSteps(a,true),"duplicate confirmation rejected");}
    check(AutomationConfig::validateSteps(AutomationConfig::defaultEventSteps(),false),"legacy Event migrates to editable steps");
    QJsonArray many;for(int i=0;i<12;++i)many.append(QJsonObject{{"action","WAIT"},{"value",.1}});check(AutomationConfig::validateSteps(many,false),"Event exceeds old five-step limit");
    {Fake f;check(UpgradeRunner::run(target,f.hooks)==UpgradeRunner::Result::Completed&&f.clicks==QStringList{"target","confirm"}&&f.navigation==QStringList{"CLICK_ASSET","ADB_BACK"},"successful flow verifies then exits");}
    for(const auto &reading:QStringList{"0/6","","6/0"}){Fake f;f.count=AutomationConfig::parseWorkerCount(reading);check(UpgradeRunner::run(target,f.hooks)==UpgradeRunner::Result::Unavailable&&f.clicks.isEmpty()&&f.navigation.isEmpty(),"zero or unknown never clicks target or upgrade");}
    {Fake f;f.count=AutomationConfig::parseWorkerCount("");f.hooks.checkWorkerEnabled=false;
        check(UpgradeRunner::run(target,f.hooks)==UpgradeRunner::Result::Completed
              &&f.workerReads==0&&f.clicks==QStringList{"target","confirm"},
              "disabled Worker gate skips OCR but keeps target/confirmation");}
    {Fake f;f.count=AutomationConfig::parseWorkerCount("");f.hooks.checkWorkerEnabled=false;f.captureOk=false;
        check(UpgradeRunner::run(target,f.hooks)==UpgradeRunner::Result::Failed
              &&f.workerReads==0&&f.clicks==QStringList{"target"},
              "disabled Worker gate still blocks payment on verification failure");}
    {Fake f;f.missing="confirm";check(UpgradeRunner::run(target,f.hooks)==UpgradeRunner::Result::Failed&&f.clicks.isEmpty()&&f.workerReads==0,"missing flow asset fails before actions");}
    {Fake f;f.initialBusy=true;check(UpgradeRunner::run(target,f.hooks)==UpgradeRunner::Result::Failed&&!f.clicks.contains("confirm"),"existing indicator cannot count as new upgrade");}
    {Fake f;f.captureOk=false;check(UpgradeRunner::run(target,f.hooks)==UpgradeRunner::Result::Failed&&!f.clicks.contains("confirm"),"capture failure before confirm prevents spend");}
    {Fake f;f.failClick="confirm";check(UpgradeRunner::run(target,f.hooks)==UpgradeRunner::Result::Uncertain&&f.clicks.count("confirm")==1&&!f.navigation.contains("ADB_BACK"),"uncertain confirmation never repeats or continues");}
    {Fake f;f.verified=false;check(UpgradeRunner::run(target,f.hooks)==UpgradeRunner::Result::Uncertain&&f.clicks.count("confirm")==1&&!f.navigation.contains("ADB_BACK"),"missing success marker stops after one confirmation");}
    {Fake f;f.stop=true;check(UpgradeRunner::run(target,f.hooks)==UpgradeRunner::Result::Stopped&&f.clicks.isEmpty(),"Stop prevents actions");}
    const QJsonArray region{0.10,0.05,0.42,0.21};
    check(AutomationConfig::validUpgradeMoreCostRect(region),"valid normalized price crop");
    check(!AutomationConfig::validUpgradeMoreCostRect({0.85,0.05,0.42,0.21}),
        "out-of-button crop rejected");
    check(!AutomationConfig::validUpgradeMoreCostRect({0.10,0.05,0.0,0.21}),
        "empty crop rejected");
    const auto configured=AutomationConfig::normalized({
        {"upgrade_more_gold_cost_rect",region},
        {"upgrade_more_elixir_cost_rect",QJsonArray{1.2,0.0,0.2,0.2}},
        {"existing_metadata","keep"}});
    check(AutomationConfig::upgradeMoreCostRect(configured,"upgrade_gold")==region,
        "valid custom gold ROI survives normalization");
    check(AutomationConfig::upgradeMoreCostRect(configured,"upgrade_elixir").isEmpty()
        && !configured.contains("upgrade_more_elixir_cost_rect"),
        "invalid elixir ROI reverts to AUTO");
    check(configured.value("existing_metadata").toString()=="keep",
        "unrelated automation metadata remains intact");
    QTemporaryDir tmp;QFile file(tmp.filePath("wall.json"));file.open(QIODevice::WriteOnly);file.write(QJsonDocument(QJsonObject{{"version",1},{"unknown","keep"},{"steps",QJsonArray{QJsonObject{{"action","WAIT"},{"value",.2}}}}}).toJson());file.close();
    auto migrated=WallFlowStore::load(file.fileName(),&error);check(error.isEmpty()&&migrated["version"]==3&&migrated["steps"].toArray()[0].toObject()["action"]=="CHECK_WORKER"&&migrated["unknown"]=="keep","v1 Wall gets worker checkpoint with metadata preserved");
    check(!WallFlowStore::validate(QJsonArray{QJsonObject{{"action","WAIT"},{"value",.2}}}),"wall cannot omit checkpoint");
    check(WallFlowStore::validate({}),"empty Wall remains disabled");
}

// Exercise the real navigation and section picker. No ADB connection or runtime is started.
void pageLayoutTests(MainWindow &window)
{
    const QList<QByteArray> pages{"DashboardV2","ConfigPage","LineupPage","ToolsPage","LogPage","InstancesPage"};
    const auto buttons = window.findChildren<QToolButton *>("DesktopNavButton");
    check(buttons.size()==pages.size(), "one navigation button per page");
    auto *navigation = buttons.first()->group();
    auto *picker = child<QComboBox>(&window,"ToolsSectionPicker");
    auto *stack = child<QStackedWidget>(&window,"ToolsContent");
    auto *tabs = child<QTabWidget>(&window,"AutomationTabs");
    check(navigation && picker->count()==12 && stack->count()==12, "all Tools sections accessible");

    auto checkViewport = [&window](const QSize &size) {
        // Reflow on resize can also change the viewport when its scrollbar appears.
        for (int i=0; i<3; ++i) QApplication::processEvents();
        check(window.size()==size, "page does not force a larger window");
        for (auto *area : window.findChildren<QScrollArea *>()) {
            if (area->isVisible())
                check(area->horizontalScrollBar()->maximum()==0, "visible page fits horizontally");
        }
    };
    for (int language : {0,1}) {
        child<QComboBox>(&window,"LanguageCombo")->setCurrentIndex(language);
        check(UiLanguage::isEnglish()==(language==1), "language switch");
        for (const QSize size : {QSize(740,520),QSize(1024,740)}) {
            window.resize(size);
            for (int i=0; i<pages.size(); ++i) {
                auto *button = navigation->button(i);
                check(button && button->isEnabled(), "page is reachable");
                button->click();
                checkViewport(size);
                auto *page = child<QWidget>(&window,pages.at(i).constData());
                check(button->isChecked() && page->isVisible(), "navigation opens the correct page");
                check(child<QLabel>(page,"DashboardHeading")->isVisible(), "page title visible");
                if (i==2) {
                    auto *clicks = child<QSpinBox>(page,"LineupHeroClicksSpin");
                    auto *delay = child<QDoubleSpinBox>(page,"LineupSpellDelaySpin");
                    check(clicks->isVisible() && clicks->value()==3 && clicks->height()>=25, "hero click control fits");
                    check(delay->isVisible() && delay->value()==1.5 && delay->height()>=25, "spell delay control fits");
                } else if (i==3) {
                    for (int id=0; id<stack->count(); ++id) {
                        picker->setCurrentIndex(picker->findData(id));
                        checkViewport(size);
                        check(stack->currentIndex()==id && stack->currentWidget()->isVisible(), "Tools section ID mapping");
                        if (id==0) {
                            auto *drawer = child<QWidget>(page,"AssetCreateDrawer");
                            QPushButton *add = nullptr;
                            for (auto *candidate : page->findChildren<QPushButton *>())
                                if (candidate->property("opensAssetForm").toBool()) add = candidate;
                            check(add && add->isVisible(), "Add asset stays reachable");
                            add->click();
                            checkViewport(size);
                            check(drawer->isVisible(), "asset form opens");
                            for (auto *field : drawer->findChildren<QComboBox *>())
                                check(field->parentWidget()->rect().contains(field->geometry()), "asset form field is not clipped");
                            add->click();
                            check(!drawer->isVisible(), "asset form closes");
                        }
                        if (id!=11) continue;
                        for (int tab=0; tab<tabs->count(); ++tab) {
                            tabs->setCurrentIndex(tab);
                            checkViewport(size);
                            check(!child<QDoubleSpinBox>(page,"Policy_zoom_start_radius")->isVisible() &&
                                  !child<QDoubleSpinBox>(page,"Policy_zoom_end_radius")->isVisible(),
                                  "hidden legacy values never cover automation tabs");
                        }
                    }
                } else if (i==4) {
                    auto *pause=child<QPushButton>(page,"PauseLog");
                    auto *search=child<QLineEdit>(page,"LogSearch");
                    auto *message=child<QLabel>(page,"LogEmptyMessage");
                    search->setText("missing entry");
                    check(message->isVisible() && message->text()==UiLanguage::translate("Tidak ada log yang cocok dengan filter."),
                          "no matches has its own empty state");
                    search->clear();
                    pause->click();
                    check(pause->isChecked() && message->text()==UiLanguage::translate("Tampilan log dijeda."), "log pause works");
                    pause->click();
                    auto *log=child<QPlainTextEdit>(page,"RuntimeLog");
                    check(!pause->isChecked() && log->isReadOnly() && log->maximumBlockCount()==4000, "bounded primary log resumes");
                } else if (i==5) {
                    auto *log=child<QPlainTextEdit>(page,"SecondaryLog");
                    check(log->isVisible() && log->isReadOnly() && log->maximumBlockCount()==1500, "bounded second log visible");
                    auto *message=child<QLabel>(log,"LogEmptyMessage");
                    log->appendPlainText("fixture");
                    check(!message->isVisible() && log->toPlainText()=="fixture", "first entry hides the empty state");
                    log->clear();
                    check(message->isVisible() && log->toPlainText().isEmpty(), "clearing restores empty state outside the log");
                }
            }
        }
    }
}

void uiAndOcrTests(const QString &out)
{
    // The harness must run from its own fixture directory, never a user installation.
    check(qEnvironmentVariable("MELATI_TEST_FIXTURE_DIR")==QCoreApplication::applicationDirPath(),"isolated fixture directory required");
    ProfileManager profiles;AssetLibrary assets;
    auto config=profiles.loadConfig();config.resolution="1280x720";
    config.automation=AutomationConfig::normalized({{"max_restarts",2},{"unknown","keep"}});
    check(profiles.saveToolsAutomation(config.automation),"global Tools fixture saved before loading the editor");
    config.automation["max_restarts"] = 8; // profile saves must not overwrite global policy
    DashboardData dashboard;dashboard.upgradeBuilding=true;dashboard.upgradeHero=true;dashboard.upgradeTroops=true;
    check(profiles.saveProfile("Automation fixture",config,dashboard,{}),"profile fixture save");check(profiles.setActiveProfile("Automation fixture"),"profile fixture active");
    check(profiles.loadDashboard().upgradeBuilding&&profiles.loadDashboard().upgradeHero&&profiles.loadDashboard().upgradeTroops&&profiles.loadDashboard().upgradeWall,"four toggles persisted");
    check(profiles.saveDashboard(profiles.loadDashboard()),"dashboard migration saves without obsolete wall mode");
    ConfigPage configPage(&profiles);check(configPage.currentData().automation["max_restarts"]==2,"regular Config edits preserve automation");
    QImage icon(40,40,QImage::Format_RGB32);for(int y=0;y<40;++y)for(int x=0;x<40;++x)icon.setPixelColor(x,y,QColor((x*17+y*11)%255,(x*7+y*23)%255,(x*31+y*3)%255));
    QString id,error;check(assets.createAsset("Fixture worker","ui","worker_fixture",.95,icon,"1280x720",&id,&error),"worker fixture asset created");
    VisionEngine vision(&profiles,&assets);OcrEngine ocr(&profiles,&assets,&vision);
    auto screenFor=[&](const QString &count){QImage image(1280,720,QImage::Format_RGB32);image.fill(QColor("#263340"));QPainter p(&image);p.drawImage(100,100,icon);p.fillRect(160,95,180,60,Qt::white);p.setPen(Qt::black);QFont font("DejaVu Sans",24,QFont::Bold);p.setFont(font);p.drawText(QRect(160,95,180,60),Qt::AlignCenter,count);return image;};
    QJsonObject counter{{"asset_id",id},{"rect",QJsonArray{40.0/1280,-25.0/720,180.0/1280,60.0/720}}};
    for(const auto &count:QStringList{"6/6","1/6","0/5","2/5","5/5"}){screenFor(count).save(out+"/counter_fixture.png");const auto result=WorkerReader::read(counter,screenFor(count),&assets,&vision,&ocr);std::cout<<"OCR "<<count.toStdString()<<" -> "<<result.available<<"/"<<result.total<<" "<<result.error.toStdString()<<"\n";check(result.valid()&&result.available==count.left(1).toInt(),"real OCR reads requested fractions");}
    // Actual Clash of Clans counter captured at the user's 1/5 resolution.
    // A mistaken 75/175 reading must never be treated as a valid count.
    const QImage realCounter(QStringLiteral(MELATI_TEST_SOURCE_DIR)+"/fixtures/worker_1of5_game.png");
    check(!realCounter.isNull(),"game counter fixture loads");
    const auto realCount=WorkerReader::readCounterCrop(realCounter,ocr.resolveTesseractPath());
    check(realCount.valid()&&realCount.available==1&&realCount.total==5,
          "game counter 1/5 is read as one available builder");
    check(!WorkerReader::read(counter,QImage{},&assets,&vision,&ocr).ready(),"missing screenshot blocks worker gate");
    check(!WorkerReader::read(counter,screenFor(""),&assets,&vision,&ocr).ready(),"blank counter blocks worker gate");
    auto missing=counter;missing["asset_id"]="absent";check(!WorkerReader::read(missing,screenFor("1/6"),&assets,&vision,&ocr).ready(),"missing worker asset blocks gate");
    config=profiles.loadConfig();config.automation["builder"]=counter;auto a=targetFixture(id);a["name"]="Building fixture";auto b=a;b["name"]="Second fixture";config.automation["plans"]=QJsonObject{{"building",QJsonArray{a,b}}};check(profiles.saveToolsAutomation(config.automation),"shared target plans saved");
    AutomationPage page(&profiles,&assets,&vision,&ocr);page.setStyleSheet(Orbit::style(Theme::styleFor(true)+TealGold::stylesheet()));page.resize(590,420);page.show();QApplication::processEvents();
    auto *workerToggle=child<QCheckBox>(&page,"CheckWorkerBeforeUpgrade");
    check(workerToggle->isChecked(),"Worker toggle defaults to ON in existing profiles");
    workerToggle->setChecked(false);
    child<QPushButton>(&page,"AutomationSave")->click();
    check(!profiles.loadConfig().automation.value("check_worker_before_upgrade").toBool(true),
          "Worker OFF persists after Save");
    page.reload();
    check(!workerToggle->isChecked(),"Worker OFF restored from profile on reload");
    workerToggle->setChecked(true);
    child<QPushButton>(&page,"AutomationSave")->click();
    check(profiles.loadConfig().automation.value("check_worker_before_upgrade").toBool(),
          "Worker ON persists after Save");
    auto *builderPicker=child<QComboBox>(&page,"CounterAsset_builder");
    check(builderPicker->currentData()==id,"worker asset binding restored");
    // Switching a selector without cropping still has to write the actual
    // worker asset ID at SAVE. The missing ROI must remain fail-closed.
    builderPicker->setCurrentIndex(0);
    child<QPushButton>(&page,"AutomationSave")->click();
    check(profiles.loadConfig().automation["builder"].toObject()["asset_id"].toString().isEmpty(),
          "empty worker selector saved explicitly");
    builderPicker->setCurrentIndex(builderPicker->findData(id));
    child<QPushButton>(&page,"AutomationSave")->click();
    check(profiles.loadConfig().automation["builder"].toObject()["asset_id"]==id
        &&profiles.loadConfig().automation["builder"].toObject()["rect"].toArray().isEmpty(),
          "worker selector saved without stale counter rectangle");
    check(child<QPushButton>(&page,"UpgradeMoreSelect_gold") &&
        child<QPushButton>(&page,"UpgradeMoreSelect_elixir") &&
        child<QPushButton>(&page,"UpgradeMoreTest_gold") &&
        child<QPushButton>(&page,"UpgradeMoreReset_elixir"),
        "per-resource Upgrade More crop controls exist");
    auto *tabs=child<QTabWidget>(&page,"AutomationTabs");auto *targets=child<QTreeWidget>(&page,"UpgradeTargets");tabs->setCurrentIndex(2);QApplication::processEvents();check(targets->topLevelItemCount()==2,"multiple targets listed");
    targets->setCurrentItem(targets->topLevelItem(1));child<QPushButton>(&page,"UpgradeTargetUp")->click();child<QPushButton>(&page,"AutomationSave")->click();check(profiles.loadConfig().automation["plans"].toObject()["building"].toArray()[0].toObject()["name"]=="Second fixture","reordered targets persisted without duplicates");
    targets->setCurrentItem(targets->topLevelItem(0));
    QTimer::singleShot(0,[&]{auto *dialog=qobject_cast<QDialog *>(QApplication::activeModalWidget());check(dialog&&dialog->objectName()=="UpgradeTargetDialog","target editor opens native dialog");QApplication::processEvents();check(dialog->width()<=560,"target dialog compact width");check(child<QTreeWidget>(dialog,"AutomationSteps")->horizontalScrollBar()->maximum()==0,"target steps have no horizontal clipping");check(dialog->grab().save(out+"/upgrade_target_editor.png"),"target editor preview saved");dialog->reject();});
    child<QPushButton>(&page,"UpgradeEditTarget")->click();
    check(profiles.loadConfig().automation["plans"].toObject()["building"].toArray().size()==2,"cancel target edit preserves rows");
    child<QDoubleSpinBox>(&page,"Policy_max_restarts")->setValue(4);child<QPushButton>(&page,"AutomationSave")->click();check(profiles.loadConfig().automation["max_restarts"]==4&&profiles.loadConfig().automation["unknown"]=="keep","policy edit persisted with metadata");
    child<QDoubleSpinBox>(&page,"Policy_wall_check_attacks")->setValue(5);
    auto *zoomPicker=child<QComboBox>(&page,"ZoomMethod");
    check(zoomPicker->count()==3 && zoomPicker->currentData()=="MEMU" && zoomPicker->isEnabled(),
          "Zoom supports three methods and defaults to native MEmu");
    tabs->setCurrentIndex(1);
    auto *point = child<QPushButton>(&page,"ZoomSelectPoint");
    auto *pinch = child<QPushButton>(&page,"ZoomSelectPinch");
    check(!point->isVisible() && !pinch->isVisible(),"native zoom has no manual selectors");
    zoomPicker->setCurrentIndex(zoomPicker->findData("MEMU_WHEEL"));
    check(point->isVisible() && !pinch->isVisible(),"wheel exposes only a center selector");
    zoomPicker->setCurrentIndex(zoomPicker->findData("CUSTOM_PINCH"));
    check(!point->isVisible() && pinch->isVisible(),"pinch exposes only a four-point selector");
    zoomPicker->setCurrentIndex(zoomPicker->findData("MEMU"));
    for (const auto *key : {"Policy_zoom_start_radius","Policy_zoom_end_radius"})
        check(child<QDoubleSpinBox>(&page,key)->isHidden(),"migration fields cannot cover the title");
    child<QDoubleSpinBox>(&page,"Policy_zoom_steps")->setValue(4);
    child<QDoubleSpinBox>(&page,"Policy_zoom_step_delay_ms")->setValue(100);
    child<QPushButton>(&page,"AutomationSave")->click();
    const auto updatedAutomation=profiles.loadConfig().automation;
    check(updatedAutomation["wall_check_attacks"]==5 && updatedAutomation["zoom_method"]=="MEMU"
          &&updatedAutomation["zoom_steps"]==4 &&updatedAutomation["zoom_step_delay_ms"]==100,
          "native zoom settings and resource schedule persist in Tools");
    check(tabs->tabText(1)=="Zoom Out","native Zoom Out has its own tab");
    child<QPushButton>(&page,"ZoomResetDefault")->click();
    const auto resetAutomation=profiles.loadConfig().automation;
    check(resetAutomation.value("zoom_method").toString()=="MEMU" &&
          resetAutomation.value("zoom_steps").toDouble()==6 &&
          resetAutomation.value("zoom_step_delay_ms").toDouble()==80 &&
          resetAutomation.value("zoom_settle_ms").toDouble()==350,
          "Zoom reset restores and persists native MEmu defaults");
    page.setRuntimeRunning(true);check(!child<QPushButton>(&page,"AutomationSave")->isEnabled()&&!tabs->isEnabled(),"automation controls locked while running");page.setRuntimeRunning(false);check(tabs->isEnabled(),"automation unlocks after Stop");
    for(int i=0;i<tabs->count();++i){tabs->setCurrentIndex(i);QApplication::processEvents();check(page.width()==590,"automation remains compact");check(page.grab().save(out+QString("/automation_tab_%1.png").arg(i)),"native automation preview saved");for(auto *sc:page.findChildren<QScrollArea *>())if(sc->isVisible())check(sc->horizontalScrollBar()->maximum()==0,"automation fits without horizontal scroll");}
    check(UiLanguage::isCommand(),"a missing appearance setting selects Command");
    UiLanguage::setSkin(UiLanguage::Skin::TealGold);
    DashboardPage dashboardPage(&profiles,&assets);dashboardPage.setStyleSheet(Orbit::style(Theme::styleFor(true)+TealGold::stylesheet()));dashboardPage.resize(590,450);dashboardPage.show();QApplication::processEvents();
    bool hasLegacyWallSwitch=false;
    for (auto *toggle : dashboardPage.findChildren<ToggleSwitch *>())
        hasLegacyWallSwitch |= toggle->accessibleName()==QStringLiteral("Upgrade Wall Banyak");
    check(!hasLegacyWallSwitch,"Single Wall / Multiple Wall mode switch removed from dashboard");
    check(child<ToggleSwitch>(&dashboardPage,"UpgradeWallToggle")->toolTip().contains("Upgrade More"),
        "Wall dashboard toggle now directly describes Upgrade More");
    auto *upgradeTargetsCard=child<QWidget>(&dashboardPage,"DashboardUpgradeTargetsCard");
    auto *rankContinuation=child<QWidget>(&dashboardPage,"DashboardRankContinuation");
    auto *farmOnlyButton=child<QPushButton>(&dashboardPage,"DashboardModeFarmOnly");
    auto *rankButton=child<QPushButton>(&dashboardPage,"DashboardModeRank");
    auto *autoUpgradeButton=child<QPushButton>(&dashboardPage,"DashboardModeUpgradeFarm");
    auto *afterRankUpgrade=child<QPushButton>(&dashboardPage,"DashboardAfterUpgrade");
    check(upgradeTargetsCard->isVisible() && upgradeTargetsCard->isEnabled() &&
          rankContinuation->isVisible() && !afterRankUpgrade->isEnabled(),
          "upgrade mode keeps both panels visible and disables rank continuation");
    farmOnlyButton->click();QApplication::processEvents();
    check(upgradeTargetsCard->isVisible() && !upgradeTargetsCard->isEnabled() &&
          rankContinuation->isVisible() && !afterRankUpgrade->isEnabled() &&
          profiles.loadDashboard().mode=="FARM ONLY", "farm mode leaves settings visible and read-only");
    rankButton->click();QApplication::processEvents();
    check(rankContinuation->isVisible() && afterRankUpgrade->isEnabled() &&
          upgradeTargetsCard->isVisible() && !upgradeTargetsCard->isEnabled(),
          "rank continuation is editable in rank mode");
    afterRankUpgrade->click();QApplication::processEvents();
    check(upgradeTargetsCard->isEnabled() && profiles.loadDashboard().rankCompletedNextMode=="UPGRADE + FARM",
          "rank continuation enables targets and persists mode");
    autoUpgradeButton->click();QApplication::processEvents();
    check(upgradeTargetsCard->isEnabled() && rankContinuation->isVisible() &&
          !afterRankUpgrade->isEnabled() && profiles.loadDashboard().mode=="UPGRADE + FARM",
          "returning to upgrade mode preserves the profile keys");
    auto *advance=child<QPushButton>(&dashboardPage,"DashDisclosure");
    auto *advancePanel=child<QWidget>(&dashboardPage,"DashboardAdvancedPanel");
    check(advancePanel->isVisible(),"Teal Gold opens with advanced settings visible");
    const auto savedDashboard = profiles.loadDashboard();
    advance->click();QApplication::processEvents();
    check(!advancePanel->isVisible(),"advanced controls collapse");
    advance->click();QApplication::processEvents();
    check(advancePanel->isVisible() && profiles.loadDashboard().eventAfterReturnHome==savedDashboard.eventAfterReturnHome,
          "reopening advanced controls retains profile settings");

    check(child<ToggleSwitch>(&dashboardPage,"UpgradeTroopsToggle")->isChecked(),"dashboard research toggle loaded");child<ToggleSwitch>(&dashboardPage,"UpgradeHeroToggle")->click();check(!profiles.loadDashboard().upgradeHero,"dashboard toggle autosaves");
    const quint64 wallTotalBefore=child<QLabel>(&dashboardPage,"SessionWallCount")->text().toULongLong();
    dashboardPage.setRuntimeRunning(true);check(!child<ToggleSwitch>(&dashboardPage,"UpgradeBuildingToggle")->isEnabled(),"upgrade toggles locked to runtime snapshot");
    check(!autoUpgradeButton->isEnabled() && !farmOnlyButton->isEnabled() && !rankButton->isEnabled(),
          "Dashboard 2.0 locks operating mode during runtime");
    dashboardPage.recordWallsUpgraded(profiles.activeProfile(),1);
    dashboardPage.recordWallsUpgraded(profiles.activeProfile(),3);
    const QString expectedWallText=QString::number(wallTotalBefore+4);
    check(child<QLabel>(&dashboardPage,"SessionWallCount")->text()==expectedWallText,
          "dashboard displays only cumulative Wall count without slash");
    dashboardPage.setRuntimeRunning(false);
    // A queued payment event must still be counted after STOP.
    dashboardPage.recordWallsUpgraded(profiles.activeProfile(),2);
    const QString afterLate=QString::number(wallTotalBefore+6);
    check(child<QLabel>(&dashboardPage,"SessionWallCount")->text()==afterLate,
          "late runtime Wall event is not discarded after STOP");
    dashboardPage.reloadFromProfile();
    check(child<QLabel>(&dashboardPage,"SessionWallCount")->text()==afterLate,
          "single numeric Wall total survives session end and reload");
    check(dashboardPage.grab().save(out+"/dashboard.png"),"dashboard native preview saved");
    // Exercise the shared native buttons without creating a runtime or opening ADB.
    int starts=0,stops=0,attacks=0;
    QObject::connect(&dashboardPage,&DashboardPage::startRuntimeRequested,[&]{++starts;});
    QObject::connect(&dashboardPage,&DashboardPage::stopRuntimeRequested,[&]{++stops;});
    QObject::connect(&dashboardPage,&DashboardPage::attackNowRequested,[&]{++attacks;});
    auto *start=child<QPushButton>(&dashboardPage,"DashStartButton");
    auto *stop=child<QPushButton>(&dashboardPage,"DashStopButton");
    auto *attack=child<QPushButton>(&dashboardPage,"DashAttackButton");
    auto *wall=child<ToggleSwitch>(&dashboardPage,"UpgradeWallToggle");
    auto *originalParent=start->parentWidget();
    auto *eventToggle=advancePanel->findChild<ToggleSwitch *>();
    UiLanguage::setSkin(UiLanguage::Skin::Command);
    dashboardPage.applyAppearance(false);
    dashboardPage.fitCommand(70);
    QApplication::processEvents();
    auto *deck=child<QWidget>(&dashboardPage,"CommandDashboard");
    check(deck->isVisible() && deck->isAncestorOf(start) && start->isVisible(),
          "Command mounts existing actions on the responsive dashboard");
    advance->click();
    check(eventToggle && !eventToggle->isVisible(),"Command disclosure closes advanced switches");
    advance->click();
    check(eventToggle->isVisible(),"Command disclosure reopens advanced switches");
    farmOnlyButton->click();
    check(!wall->isEnabled() && !afterRankUpgrade->isEnabled(),"Command disables upgrade targets for Farm Only");
    rankButton->click();
    afterRankUpgrade->click();
    check(wall->isEnabled() && afterRankUpgrade->isEnabled(),"Command enables upgrade targets after Rank");
    autoUpgradeButton->click();
    start->click();
    dashboardPage.setRuntimeRunning(true);
    start->click();
    attack->click();
    check(!wall->isEnabled() && !rankButton->isEnabled() && stop->isEnabled(),"Command locks runtime options");
    stop->click();
    dashboardPage.setRuntimeRunning(false);
    attack->click();
    check(starts==1 && stops==1 && attacks==1,"each enabled action sends exactly one signal");
    check(child<QLabel>(&dashboardPage,"SessionWallCount")->text()==afterLate,"Command preserves session totals");
    UiLanguage::setSkin(UiLanguage::Skin::TealGold);
    dashboardPage.applyAppearance(false);
    check(start->parentWidget()==originalParent && start->isVisible() && !deck->isVisible(),
          "leaving Command restores the original actions");
    UiLanguage::setSkin(UiLanguage::Skin::Command);
    UiLanguage::setCurrent(UiLanguage::Language::English);UiLanguage::apply(&page);check(tabs->tabText(0)=="Workers"&&UiLanguage::translate("Upgrade otomatis")=="Automatic upgrades","new UI supports English");
    tabs->setCurrentIndex(5);child<QCheckBox>(&page,"PriceColorAdvanced")->setChecked(true);QApplication::processEvents();
    check(child<QWidget>(&page,"PriceColorSettings")->isVisible(),"advanced price colors expand");
    for(auto *sc:page.findChildren<QScrollArea *>())if(sc->isVisible())check(sc->horizontalScrollBar()->maximum()==0,"expanded color settings fit compact width");
    child<QDoubleSpinBox>(&page,"Policy_price_red_percent")->setValue(5.5);child<QPushButton>(&page,"AutomationSave")->click();
    check(profiles.loadConfig().automation["price_red_percent"]==5.5,"color settings save through real form");
    check(page.grab().save(out+"/price_color_settings.png"),"price settings native preview saved");
    page.hide();dashboardPage.hide();
    MainWindow main;main.resize(720,520);main.show();QApplication::processEvents();
    check(main.grab().save(out+"/window_dashboard_en.png"),"full compact dashboard preview");
    auto *picker=main.findChild<QComboBox *>("ToolsSectionPicker");check(picker,"Tools section picker exists");picker->setCurrentIndex(picker->findData(11));
    // Navigate via the real Tools button.
    for(auto *button:main.findChildren<QToolButton *>("DesktopNavButton"))if(button->text()=="Tools")button->click();QApplication::processEvents();
    check(main.findChild<QWidget *>("AutomationPage")->isVisible(),"Tools navigation actually shows automation");
    check(main.grab().save(out+"/window_automation_en.png"),"full automation preview");
    child<QComboBox>(&main,"LanguageCombo")->setCurrentIndex(0);QApplication::processEvents();check(main.grab().save(out+"/window_automation_id.png"),"Indonesian full automation preview");
    auto *theme = child<QComboBox>(&main,"ThemeCombo");
    auto *navigation = child<QWidget>(&main,"OrbitNavigation");
    auto *sidebar = child<QScrollArea>(&main,"TgSidebarScroll");
    auto *profile = child<QComboBox>(&main,"ProfileCombo");
    auto *active = child<QLineEdit>(&main,"ActiveProfileName");
    const QString original = active->text();
    auto *query = child<QLineEdit>(&main,"LogSearch");
    check(UiLanguage::isCommand() && theme->currentData()=="command", "Command is the initial design");
    check(main.findChildren<Orbit::Banner *>().size()==6, "one native heading per page");
    check(profile->count()>=2, "profile switch fixture exists");
    auto select = [&](const QString &skin) {
        theme->setCurrentIndex(theme->findData(skin));
        for (int i=0; i<3; ++i) QApplication::processEvents();
        const bool orbit = skin=="orbit";
        check(theme->isVisible() && UiLanguage::isOrbit()==orbit, "theme switch available");
        check(navigation->isVisible()==orbit && sidebar->isVisible()!=orbit, "only the selected navigation is visible");
        check(main.findChildren<QToolButton *>("DesktopNavButton").size()==6, "navigation buttons reused");
    };
    // Seed once. The second pass must still show the original, unsaved rows.
    LineupItem hero, spell;
    hero.type="HERO";
    hero.category="heroes";
    hero.heroSkillClicks=3;
    spell.type="SPELL";
    spell.category="spells";
    spell.spellDelaySeconds=1.5;
    child<LineupPage>(&main,"LineupPage")->setData({hero,spell});

    for (const QString &skin : QStringList{"command","orbit","teal_gold"}) {
        select(skin);
        pageLayoutTests(main);
    }
    main.resize(740,520);
    child<QComboBox>(&main,"LanguageCombo")->setCurrentIndex(0);
    profile->setCurrentIndex(profile->currentIndex()==0 ? 1 : 0);
    const QString pending = profile->currentText();
    query->setText("unsaved filter");
    for (const QString &skin : QStringList{"command","orbit","teal_gold","command","teal_gold","orbit"}) {
        select(skin);
        check(main.minimumSizeHint().width()<=740, "compact profile selection fits");
        check(profile->currentText()==pending && active->text()==original && profile->property("pending").toBool(),
              "theme change does not load a pending profile");
        check(query->text()=="unsaved filter" && child<QWidget>(&main,"InstancesPage")->isVisible(),
              "changing appearance preserves current page and filter");
        UiLanguage::initialize(QCoreApplication::applicationDirPath());
        check(UiLanguage::isOrbit()==(skin=="orbit") && UiLanguage::isCommand()==(skin=="command") && !UiLanguage::isEnglish(), "appearance and language persist together");
    }
    main.close();
}
void upgradePriceTests(const QString &out)
{
    const QString fixture=QStringLiteral(MELATI_TEST_SOURCE_DIR)+"/fixtures/";
    QImage gold(fixture+"upgrade_gold.png"),elixir(fixture+"upgrade_elixir.png");
    check(!gold.isNull()&&!elixir.isNull(),"real upgrade button fixtures load");
    const QRect localPrice(5,4,78,19);
    const QJsonArray manual{5.0/105,4.0/105,78.0/105,19.0/105};
    const auto recolored=[&](QImage button) {
        for(int y=localPrice.top();y<=localPrice.bottom();++y)for(int x=localPrice.left();x<=localPrice.right();++x){
            const auto c=button.pixelColor(x,y);
            if(c.red()>185&&std::abs(c.red()-c.green())<25&&std::abs(c.red()-c.blue())<25)button.setPixelColor(x,y,QColor(240,36,30));
        }
        return button;
    };
    const QImage redGold=recolored(gold),redElixir=recolored(elixir);
    check(VisionEngine::readUpgradePrice(gold,localPrice).state=="ACTIVE","real white price is affordable");
    check(VisionEngine::readUpgradePrice(redGold,localPrice).state=="RED","real recolored digits are insufficient");
    // When red price numerals touch, connected-component filtering can find
    // just one glyph. A strong red crop must still classify as unaffordable.
    QImage mergedRed(40,24,QImage::Format_RGB32);mergedRed.fill(QColor("#d8c8a5"));
    {QPainter p(&mergedRed);p.fillRect(QRect(5,5,18,15),QColor(240,36,30));}
    check(VisionEngine::readUpgradePrice(mergedRed,mergedRed.rect()).state=="RED",
          "single merged red text component is recognized as RED");
    for(const QColor &color:{QColor(Qt::white),QColor(Qt::black),QColor("#d8c8a5")}){
        QImage blank(80,25,QImage::Format_RGB32);blank.fill(color);
        check(!VisionEngine::readUpgradePrice(blank,blank.rect()).readable(),"uniform white/dark/beige is UNKNOWN");
    }
    check(!VisionEngine::readUpgradePrice(gold,QRect(-1,0,80,20)).readable(),"clipped price is UNKNOWN");
    auto threshold=AutomationConfig::normalized({{"price_red_percent",50},{"price_white_percent",2.7}});
    check(threshold["price_white_percent"]==2.7&&threshold["price_red_percent"]==50,"custom color limits retained");
    check(VisionEngine::readUpgradePrice(redGold,localPrice,threshold).state=="UNKNOWN","below configured red minimum cannot become ACTIVE");
    check(AutomationConfig::number({{"price_red_hue",999}},"price_red_hue")==30,"invalid hue range clamped");
    ProfileManager profiles;AssetLibrary assets;QString id,error;
    check(assets.createAsset("Gold price fixture","buttons","upgrade_gold",.9,gold,"640x360",&id,&error),"Gold template created");
    check(assets.createAsset("Elixir price fixture","buttons","upgrade_elixir",.9,elixir,"640x360",&id,&error),"Elixir template created");
    VisionEngine vision(&profiles,&assets);
    // Actual CoC red Add Wall label, with a white-label template to reproduce
    // a stored asset captured BEFORE the game disabled the Add Wall control.
    const QImage addRed(fixture+"add_wall_red.png");
    const QImage addWhite(fixture+"add_wall_white.png");
    check(!addRed.isNull()&&!addWhite.isNull(),"Add Wall capture fixtures load");
    check(VisionEngine::readAddWallLabel(addRed,addRed.rect()).state=="RED",
          "red Add Wall text disables further Add clicks");
    check(VisionEngine::readAddWallLabel(addWhite,addWhite.rect()).state=="ACTIVE",
          "white Add Wall text permits an Add click");
    QImage unreadableAdd=addWhite;
    {QPainter p(&unreadableAdd);p.fillRect(QRect(0,70,addWhite.width(),40),QColor("#c4b697"));}
    check(!VisionEngine::readAddWallLabel(unreadableAdd,unreadableAdd.rect()).readable(),
          "unreadable Add Wall label does not permit a blind click");
    check(assets.createAsset("Add Wall white fixture","buttons","add_wall",.96,
          addWhite,"640x360",&id,&error),"white Add Wall template created");
    auto addFrame=[&](const QImage &button){
        QImage image(640,360,QImage::Format_RGB32);
        image.fill(QColor("#1c4940"));
        QPainter p(&image);p.drawImage(65,105,button);
        return image;
    };
    const auto addFullRed=vision.detectUpgradeMoreAddWallState(addFrame(addRed));
    check(addFullRed.found&&addFullRed.state=="RED" &&
          addFullRed.buttonRect.topLeft()==QPoint(65,105),
          "white-template tower match still identifies RED Add Wall");
    const auto addFullWhite=vision.detectUpgradeMoreAddWallState(addFrame(addWhite));
    check(addFullWhite.found&&addFullWhite.state=="ACTIVE",
          "ACTIVE Add Wall state still works after partial matching change");
    const auto addBlank=vision.detectUpgradeMoreAddWallState(addFrame(unreadableAdd));
    check(!addBlank.readable(),"uncertain text cannot be interpreted as ACTIVE");
    auto frame=[&](QPoint gp,QPoint ep,bool red,bool showGold=true){
        QImage image(640,360,QImage::Format_RGB32);image.fill(QColor("#173f2d"));QPainter p(&image);
        if(showGold)p.drawImage(gp,red?redGold:gold);p.drawImage(ep,red?redElixir:elixir);return image;
    };
    auto before=frame({40,215},{170,215},false);
    auto first=vision.detectUpgradeMoreResourceState("upgrade_gold",before,nullptr,manual);
    check(first.readable()&&first.state=="ACTIVE"&&first.buttonRect.topLeft()==QPoint(40,215),"Gold matched at initial position");
    auto initialAuto=vision.detectUpgradeMoreResourceState("upgrade_elixir",before);
    check(initialAuto.readable()&&initialAuto.state=="ACTIVE","AUTO reads actual white digits");
    // Simulate Add/Remove moving both controls and changing white prices to red.
    auto moved=frame({320,210},{50,50},true);
    const auto later=vision.detectUpgradeMoreResourceState("upgrade_gold",moved,nullptr,manual);
    const auto laterElixir=vision.detectUpgradeMoreResourceState("upgrade_elixir",moved,&later,manual);
    check(later.readable()&&later.state=="RED"&&later.buttonRect.topLeft()==QPoint(320,210),"moving Gold reacquired with current red price");
    check(later.costRect.topLeft()==QPoint(325,214)&&later.center!=first.center,"price crop and click center follow new button");
    check(laterElixir.readable()&&laterElixir.state=="RED"&&laterElixir.buttonRect.topLeft()==QPoint(50,50),"Elixir may move left/above Gold without row lock");
    check(!VisionEngine::readUpgradePrice(moved,first.costRect).readable(),"old coordinates are not considered affordable");
    check(!vision.detectUpgradeMoreResourceState("upgrade_gold",frame({320,210},{50,50},false,false),nullptr,manual).found,"missing Gold cannot match Elixir");
    // False-positive regression: two buttons have nearly identical hammer
    // artwork, but the GOLD matcher must never claim the purple coin position.
    const auto independentGold=vision.detectUpgradeMoreResourceState("upgrade_gold",before);
    const auto independentElixir=vision.detectUpgradeMoreResourceState("upgrade_elixir",before);
    check(independentGold.readable()&&independentElixir.readable()&&
          !independentGold.buttonRect.intersects(independentElixir.buttonRect),
          "Gold and Elixir independently resolve to distinct resource icons");
    const auto elixirOnly=frame({320,210},{50,50},false,false);
    check(vision.detectUpgradeMoreResourceState("upgrade_elixir",elixirOnly).readable() &&
          !vision.detectUpgradeMoreResourceState("upgrade_gold",elixirOnly).found,
          "Elixir-only screen can never be relabeled as Gold");
    // Regression for user report: TEST sees the Elixir template at 0.98+
    // but the strict runtime HSV blob filter rejects a softened purple icon.
    // The high-confidence, color-sensitive asset fallback must recover it
    // while Gold still cannot claim the Elixir-only button.
    QImage softerElixir=elixir.convertToFormat(QImage::Format_RGB32);
    for (int yy=0;yy<int(softerElixir.height()*.34);++yy) {
        for (int xx=int(softerElixir.width()*.65);xx<softerElixir.width();++xx) {
            QColor c=softerElixir.pixelColor(xx,yy);
            const int hue=c.hsvHue();
            if (hue>=244 && hue<=356 && c.hsvSaturation()>70 && c.value()>70) {
                c.setHsv(hue,50,c.value());
                softerElixir.setPixelColor(xx,yy,c);
            }
        }
    }
    const QImage softScreen=frame({320,210},{50,50},false,false).convertToFormat(QImage::Format_RGB32);
    QImage softenedFrame=softScreen;
    {QPainter painter(&softenedFrame);painter.drawImage(50,50,softerElixir);}
    const auto elixirAsset=assets.assetsForRole("upgrade_elixir");
    check(!elixirAsset.isEmpty(),"elixir test asset exists");
    const auto visualTest=vision.detectAssetOnImage(elixirAsset.front().id,softenedFrame);
    QString recoveryReason;
    const auto recovered=vision.detectUpgradeMoreResourceState(
        "upgrade_elixir",softenedFrame,nullptr,{}, {},&recoveryReason);
    check(visualTest.found&&visualTest.score>=0.85,
          "Vision TEST matches softer Elixir icon");
    check(recovered.readable() && recovered.state=="ACTIVE" &&
          recoveryReason.startsWith("ASSET_FALLBACK") &&
          recovered.buttonRect.topLeft()==QPoint(50,50),
          "runtime fallback recovers TEST-positive softened Elixir button");
    check(!vision.detectUpgradeMoreResourceState("upgrade_gold",softenedFrame).found,
          "softened Elixir never becomes a Gold payment button");
    QImage obscured=softenedFrame;
    {QPainter painter(&obscured);painter.fillRect(QRect(50,50,105,105),QColor("#123f2e"));}
    check(!vision.detectUpgradeMoreResourceState("upgrade_elixir",obscured).found,
          "fallback fails closed when Elixir disappears");

    // Reproduce the user's intermittent false NOT_FOUND: the beige button
    // surrounding a real purple Elixir droplet contains enough yellow pixels
    // to exceed the droplet count. Currency identity must use PURPLE presence
    // and a coherent blob, not require purple to dominate beige.
    QImage realGold(fixture+"real_gold_active.png");
    QImage realElixirWhite(fixture+"real_elixir_active.png");
    QImage realElixirRed(fixture+"real_elixir_red.png");
    check(!realGold.isNull() && !realElixirWhite.isNull() && !realElixirRed.isNull(),
          "user screenshot payment crops are available");
    QImage realScenario(1280,720,QImage::Format_RGB32);
    realScenario.fill(QColor("#214b36"));
    const QPoint realGoldPoint(560,515), realElixirPoint(700,515);
    {
        QPainter painter(&realScenario);
        painter.drawImage(realGoldPoint,realGold);
        painter.drawImage(realElixirPoint,
            realElixirRed.scaled(realElixirWhite.size(),Qt::IgnoreAspectRatio,
                                 Qt::SmoothTransformation));
    }
    AssetLibrary realAssets;
    QString realAssetId;
    check(realAssets.createAsset("Screenshot Gold active","buttons","upgrade_gold",.78,
        realGold,"1280x720",&realAssetId,&error),"real Gold screenshot asset created");
    check(realAssets.createAsset("Screenshot Elixir active","buttons","upgrade_elixir",.78,
        realElixirWhite,"1280x720",&realAssetId,&error),"real Elixir screenshot asset created");
    VisionEngine realVision(&profiles,&realAssets);
    const QJsonArray realPriceArea{.04,.04,.68,.22};
    QString realGoldDiagnostic,realElixirDiagnostic;
    const auto activeRealGold=realVision.detectUpgradeMoreResourceState(
        "upgrade_gold",realScenario,nullptr,realPriceArea,{},&realGoldDiagnostic);
    const auto redRealElixir=realVision.detectUpgradeMoreResourceState(
        "upgrade_elixir",realScenario,nullptr,realPriceArea,{},&realElixirDiagnostic);
    check(activeRealGold.readable() && activeRealGold.state=="ACTIVE" &&
          activeRealGold.buttonRect.topLeft()==realGoldPoint,
          "real Gold price remains ACTIVE when Elixir turned RED");
    check(redRealElixir.found && redRealElixir.state=="RED" &&
          redRealElixir.buttonRect.topLeft()==realElixirPoint,
          "Elixir is still FOUND as RED despite yellow beige frame");
    check(!activeRealGold.buttonRect.intersects(redRealElixir.buttonRect),
          "real currency buttons have separate click targets");
    check(realScenario.save(out+"/wall_real_red_elixir_regression.png"),
          "visual regression frame saved");

    const auto blankManual=vision.detectUpgradeMoreResourceState("upgrade_gold",before,nullptr,{.14,.89,.60,.08});
    check(blankManual.found&&!blankManual.readable(),"matched button with blank manual area stays UNKNOWN");
    // A uniform AUTO price region also must not silently become ACTIVE.
    auto noPrice=gold;{QPainter p(&noPrice);p.fillRect(localPrice,QColor("#d8c8a5"));}
    auto blankFrame=before;{QPainter p(&blankFrame);p.drawImage(40,215,noPrice);}
    const auto blankAuto=vision.detectUpgradeMoreResourceState("upgrade_gold",blankFrame);
    check(blankAuto.found&&!blankAuto.readable(),"AUTO blank price fails closed");
    const auto scaled=before.scaled(1280,720,Qt::IgnoreAspectRatio,Qt::SmoothTransformation);
    const auto atScale=vision.detectUpgradeMoreResourceState("upgrade_gold",scaled,nullptr,manual);
    check(atScale.readable()&&qAbs(atScale.center.x()-first.center.x()*2)<=2,"button and manual crop scale with resolution");
    check(moved.save(out+"/moving_price_fixture.png"),"moving-button regression frame saved");
    auto cfg=profiles.loadConfig();cfg.automation["price_red_percent"]=7.2;
    cfg.automation["upgrade_more_gold_cost_rect"]=manual;
    check(profiles.saveToolsAutomation(cfg.automation)&&profiles.loadConfig().automation["price_red_percent"]==7.2&&
        AutomationConfig::upgradeMoreCostRect(profiles.loadConfig().automation,"gold")==manual,"price crop and thresholds persist across profiles");
}

int main(int argc,char **argv)
{
    if (argc>1 && QByteArray(argv[1])=="-s") {
        return argc>=7 && QByteArray(argv[2])=="127.0.0.1:21503" &&
               QByteArray(argv[3])=="shell" && QByteArray(argv[4])=="input" &&
               (QByteArray(argv[5])=="tap" || QByteArray(argv[5])=="swipe") ? 0 : 1;
    }
    QApplication app(argc,argv);app.setStyle("Fusion");QTemporaryDir temp;UiLanguage::initialize(temp.path());UiLanguage::install(&app);app.setPalette(Theme::palette());
    const QString out=argc>1?QString::fromLocal8Bit(argv[1]):temp.path()+"/preview";QDir().mkpath(out);
    try{coreTests();HeroSkillTimingFixture::run();uiAndOcrTests(out);upgradePriceTests(out);std::cout<<"PASS "<<checks<<" automation checks\n";return 0;}
    catch(const std::exception &e){std::cerr<<"FAIL after "<<checks<<": "<<e.what()<<"\n";return 1;}
}
