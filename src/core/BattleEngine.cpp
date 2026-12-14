#include "ScrollStep.h"
#include "ZoomStep.h"
#include "CustomPinch.h"
#include "BattleEngine.h"
#include "AutomationConfig.h"
#include "AssetLibrary.h"
#include "ProfileManager.h"
#include "VisionEngine.h"
#include "BattlePopupStore.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QProcess>
#include <QProcessEnvironment>
#include <QStandardPaths>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QSet>
#include <QThread>

#include <algorithm>
#include <cmath>
#include <utility>

namespace {
constexpr const char *CocPackage = "com.supercell.clashofclans";

QString normRes(QString v) {
    v = v.trimmed().toLower(); v.remove(' ');
    const auto p = v.split('x');
    if (p.size() != 2) return "1920x1080";
    bool a=false,b=false; const int w=p[0].toInt(&a), h=p[1].toInt(&b);
    return (a && b && w>0 && h>0) ? QString("%1x%2").arg(w).arg(h) : QString("1920x1080");
}

QJsonObject loadObject(const QString &path) {
    QFile f(path); if (!f.open(QIODevice::ReadOnly)) return {};
    QJsonParseError e; auto d=QJsonDocument::fromJson(f.readAll(), &e);
    return (e.error==QJsonParseError::NoError && d.isObject()) ? d.object() : QJsonObject{};
}

QJsonArray loadSteps(const QString &path) { return loadObject(path).value("steps").toArray(); }

double num(const QJsonValue &v, double fallback) {
    if (v.isDouble()) return v.toDouble(fallback);
    if (v.isString()) { bool ok=false; double x=v.toString().trimmed().toDouble(&ok); if(ok) return x; }
    return fallback;
}

QString roleLabel(const QString &r) {
    static const QHash<QString,QString> m{
        {"return_home","Return Home Button"},{"warning_red","Invalid Deploy / Red Warning"},
        {"end_battle","End Battle Button"},{"surrender","Surrender Button"},{"forward","Forward Button"},
        {"end_confirm","End Battle Confirm Button"},{"event_step_1","Event Step 1"},
        {"event_step_2","Event Step 2"},{"event_step_3","Event Step 3"},
        {"event_step_4","Event Step 4"},{"event_step_5","Event Step 5"}
    };
    return m.value(r,r);
}
}

BattleEngine::BattleEngine(ProfileManager *pm, AssetLibrary *al, VisionEngine *ve,
                           std::atomic_bool *stop, MessageCallback logger, MessageCallback stat,
                           EventCallback battleStarted, EventCallback recoveryAction)
    : m_profileManager(pm), m_assetLibrary(al), m_visionEngine(ve), m_stopRequested(stop),
      m_log(std::move(logger)), m_status(std::move(stat)),
      m_battleStarted(std::move(battleStarted)), m_recoveryAction(std::move(recoveryAction)) {}

bool BattleEngine::stopped() const { return m_stopRequested && m_stopRequested->load(); }
void BattleEngine::log(const QString &s) const { if(m_log) m_log(s); }
void BattleEngine::status(const QString &s) const { if(m_status) m_status(s); }

bool BattleEngine::sleepInterruptible(double sec) const {
    qint64 total=qRound64(std::max(0.0,sec)*1000.0), elapsed=0;
    while(elapsed<total) { if(stopped()) return false; qint64 c=std::min<qint64>(50,total-elapsed); QThread::msleep((unsigned long)c); elapsed+=c; }
    return !stopped();
}

QString BattleEngine::adbPath() const {
    if(!m_profileManager) return {}; QString s=m_profileManager->loadConfig().adbPath.trimmed(); s.remove('"'); return s;
}
QString BattleEngine::adbDevice() const { return m_profileManager ? QString("127.0.0.1:%1").arg(m_profileManager->loadConfig().port) : QString{}; }

bool BattleEngine::process(const QString &program,const QStringList &args,int timeout,QByteArray *out,int *exitCode) const {
    QProcess p; p.setProgram(program); p.setArguments(args); p.start();
    if(!p.waitForStarted(std::min(timeout,10000))) return false;
    if(!p.waitForFinished(timeout)) { p.kill(); p.waitForFinished(3000); return false; }
    if(out) *out=p.readAllStandardOutput(); if(exitCode) *exitCode=p.exitCode();
    return p.exitStatus()==QProcess::NormalExit;
}

bool BattleEngine::adbCommand(const QStringList &cmd,int timeout) const {
    QStringList a{"-s",adbDevice()}; a.append(cmd); int ec=-1;
    return process(adbPath(),a,timeout,nullptr,&ec) && ec==0;
}
bool BattleEngine::adbClick(int x,int y) const { return adbCommand({"shell","input","tap",QString::number(x),QString::number(y)}); }
bool BattleEngine::adbSwipePress(int x,int y,int d) const { return adbCommand({"shell","input","swipe",QString::number(x),QString::number(y),QString::number(x),QString::number(y),QString::number(d)}); }
bool BattleEngine::adbAtomicSelectAndDrop(int sx,int sy,int dx,int dy) const {
    auto adbAlive = [this]() -> bool {
        QByteArray out;
        int ec = -1;
        QStringList args{"-s", adbDevice(), "get-state"};
        return process(adbPath(), args, 3000, &out, &ec)
            && ec == 0
            && out.trimmed() == "device";
    };

    auto pressWithRetry = [this, &adbAlive](int x, int y, const QString &phase) -> bool {
        for (int attempt = 1; attempt <= 3; ++attempt) {
            if (stopped()) return false;
            if (adbSwipePress(x, y, 100)) return true;

            if (!adbAlive()) {
                log(QString("   ❌ [ADB] %1 gagal dan device tidak lagi connected.").arg(phase));
                return false;
            }

            if (attempt < 3) {
                log(QString("   ⚠️ [ADB] %1 gagal (attempt %2/3), ADB masih connected. Retry...")
                    .arg(phase).arg(attempt));
                if (!sleepInterruptible(.15)) return false;
            }
        }
        return false;
    };

    if (!pressWithRetry(sx, sy, "Select spell slot"))
        return false;

    QThread::msleep(50);

    if (pressWithRetry(dx, dy, "Drop spell"))
        return true;

    // Satu recovery terakhir: bila drop command gagal namun ADB tetap hidup,
    // select ulang slot lalu coba drop sekali lagi. Ini mencegah satu hiccup ADB
    // mengakhiri seluruh Rank battle.
    if (adbAlive() && !stopped()) {
        log("   ⚠️ [ADB] Spell gesture belum berhasil. Re-select slot untuk final retry...");
        if (pressWithRetry(sx, sy, "Re-select spell slot")) {
            QThread::msleep(80);
            if (pressWithRetry(dx, dy, "Final drop spell"))
                return true;
        }
    }

    return false;
}
bool BattleEngine::adbExecuteChain(const QStringList &commands) const {
    for(int i=0;i<commands.size();i+=50) if(!adbCommand({"shell",commands.mid(i,50).join(';')})) return false;
    return true;
}

bool BattleEngine::adbScrollStep(const QJsonObject &step) const {
    ScrollStep::Hooks h;
    QImage initialScreen;
    h.stopped = [this]() { return stopped(); };
    h.screenSize = [this, &initialScreen]() { QString error; initialScreen = m_visionEngine ? m_visionEngine->captureScreenshot(&error) : QImage(); return initialScreen.size(); };
    h.hasRole = [this](const QString &role) { return m_assetLibrary && !m_assetLibrary->assetsForRole(role).isEmpty(); };
    h.visible = [this, &initialScreen](const QString &role, const QSize &size) -> std::optional<bool> {
        if (!m_visionEngine) return std::nullopt;
        QString error;
        const QImage image = initialScreen.isNull() ? m_visionEngine->captureScreenshot(&error) : initialScreen;
        initialScreen = QImage();
        if (image.isNull() || image.size() != size) return std::nullopt;
        return detectRoleOnImage(role, image).found;
    };
    h.command = [this](const QStringList &args) { return adbCommand(args); };
    h.sleep = [this](double seconds) { return sleepInterruptible(seconds); };
    h.log = [this](const QString &message) { log(message); };
    QString error; bool ok = ScrollStep::run(step, h, &error);
    if (!ok && !stopped() && !error.isEmpty()) log("[SCROLL] " + error);
    return ok;
}

QString BattleEngine::findMemucExecutable() const {
    QStringList candidates;
    const QFileInfo adbFile(adbPath());
    if(!adbFile.absolutePath().isEmpty()){
        candidates << QDir(adbFile.absolutePath()).filePath("memuc.exe")
                   << QDir(adbFile.absolutePath()).filePath("memuc");
    }
    const QString pathExe=QStandardPaths::findExecutable("memuc.exe"); if(!pathExe.isEmpty()) candidates<<pathExe;
    const QString pathPlain=QStandardPaths::findExecutable("memuc"); if(!pathPlain.isEmpty()) candidates<<pathPlain;
    const auto env=QProcessEnvironment::systemEnvironment();
    candidates << QDir(env.value("ProgramFiles",R"(C:\Program Files)")).filePath("Microvirt/MEmu/memuc.exe")
               << QDir(env.value("ProgramFiles(x86)",R"(C:\Program Files (x86))")).filePath("Microvirt/MEmu/memuc.exe");
    for(const QString &c:candidates) if(!c.isEmpty() && QFileInfo(c).isFile()) return QFileInfo(c).absoluteFilePath();
    return {};
}

int BattleEngine::memuVmIndex(const QString &memuc) const {
    if(!m_profileManager) return -1;
    const int port=m_profileManager->loadConfig().port, delta=port-21503;
    if(delta>=0 && delta%10==0) return delta/10;
    // Unknown ADB port mapping: skip zoom rather than affect another emulator.
    Q_UNUSED(memuc);
    return -1;
}

bool BattleEngine::zoomOutFlow(int steps) const {
    const auto config=m_profileManager ? m_profileManager->loadConfig().automation : QJsonObject{};
    // Custom Protocol B is opt-in. Legacy ADB_PINCH remains disabled.
    if (config.value("zoom_method").toString()=="CUSTOM_PINCH") {
        QString error;
        const QImage screenshot=m_visionEngine ? m_visionEngine->captureScreenshot(&error) : QImage();
        if(screenshot.isNull()) { log("[CUSTOM PINCH] Screenshot gagal: "+error);return false; }
        ZoomStep::HostHooks hooks;
        hooks.stopped=[this](){return stopped();};
        hooks.sleep=[this](double seconds){return sleepInterruptible(seconds);};
        hooks.log=[this](const QString &message){log(message);};
        const bool ok=CustomPinch::run(adbPath(),adbDevice(),screenshot.size(),config,steps,hooks,&error);
        if(!ok&&!stopped())log("[CUSTOM PINCH] "+error);
        return ok;
    }
    const QString memuc=findMemucExecutable();
    if(memuc.isEmpty()){ log("   ❌ [FLOW] memuc.exe tidak ditemukan untuk ZOOM_OUT."); return false; }
    const int vm=memuVmIndex(memuc);
    if(vm<0){ log("   ❌ [FLOW] Instance MEmu tidak bisa ditentukan untuk ZOOM_OUT."); return false; }
    if(config.value("zoom_method").toString()=="MEMU_WHEEL"){
        QString captureError;
        const QImage screenshot=m_visionEngine ? m_visionEngine->captureScreenshot(&captureError) : QImage();
        if(screenshot.isNull()) { log("[ZOOM CURSOR] Screenshot gagal: "+captureError);return false; }
        ZoomStep::HostHooks hooks;
        hooks.stopped=[this](){return stopped();};
        hooks.sleep=[this](double seconds){return sleepInterruptible(seconds);};
        hooks.log=[this](const QString &message){log(message);};
        QString error;
        const bool ok=ZoomStep::ctrlWheelZoom(memuc,vm,screenshot.size(),config,steps,hooks,&error);
        if(!ok&&!stopped())log("[ZOOM CURSOR] "+error);
        return ok;
    }
    bool success=false; const int total=std::clamp(steps,1,20);
    for(int i=0;i<total;++i){
        if(stopped()) return false; int ec=-1;
        if(process(memuc,{"zoomout","-i",QString::number(vm)},5000,nullptr,&ec) && ec==0) success=true;
        if(!sleepInterruptible(AutomationConfig::number(config,"zoom_step_delay_ms")/1000.0)) return false;
    }
    if(success){
        if(!sleepInterruptible(AutomationConfig::number(config,"zoom_settle_ms")/1000.0))return false;
        log(QString("   🔍 [FLOW] ZOOM OUT x%1 selesai.").arg(total));return true;
    }
    return false;
}

QString BattleEngine::foregroundPackage() const {
    struct Probe{QStringList c,m;};
    const QList<Probe> probes{
        {{"shell","dumpsys","window","windows"},{"mCurrentFocus","mFocusedApp"}},
        {{"shell","dumpsys","activity","activities"},{"mResumedActivity","topResumedActivity","ResumedActivity"}}
    };
    const QRegularExpression rx(R"(\b([A-Za-z][A-Za-z0-9._]+)/(?:[A-Za-z0-9._$]+))");
    for(const auto &pr:probes) {
        QStringList a{"-s",adbDevice()}; a.append(pr.c); QByteArray o; if(!process(adbPath(),a,6000,&o)) continue;
        for(const QString &line:QString::fromLocal8Bit(o).split('\n')) {
            bool marker=false; for(const QString &m:pr.m) if(line.contains(m)){marker=true;break;} if(!marker) continue;
            auto match=rx.match(line); if(match.hasMatch()) return match.captured(1);
        }
    }
    return {};
}

bool BattleEngine::bringCocToForeground() {
    log("   ↻ [FOREGROUND] Membawa Clash of Clans kembali ke depan...");
    adbCommand({"shell","monkey","-p",CocPackage,"-c","android.intent.category.LAUNCHER","1"});
    log("   ⏳ [FOREGROUND] Menunggu Clash of Clans siap 15 detik...");
    if(!sleepInterruptible(15.0)) return false;
    bool ok=foregroundPackage()==CocPackage; if(ok) log("   ✅ [FOREGROUND] Clash of Clans aktif kembali."); return ok;
}
bool BattleEngine::recoverCocForegroundIfNeeded() {
    QString a=foregroundPackage(); if(a.isEmpty() || a==CocPackage) return false;
    log(QString("⚠️ [FOREGROUND] Terdeteksi app lain di emulator: %1").arg(a)); bringCocToForeground(); return true;
}

VisionMatch BattleEngine::detectRoleOnImage(const QString &role,const QImage &screen) const {
    VisionMatch best; if(!m_assetLibrary||!m_visionEngine||screen.isNull()) return best; QString e;
    for(const auto &a:m_assetLibrary->assetsForRole(role)) {
        if(!a.enabled) continue; auto f=m_visionEngine->detectAssetOnImage(a.id,screen,&e);
        if(f.found && (!best.found || f.variantPriority < best.variantPriority ||
            (f.variantPriority == best.variantPriority && f.score > best.score))) best=f;
    }
    return best;
}
VisionMatch BattleEngine::detectRole(const QString &role) const {
    if(!m_visionEngine) return {}; QString e; auto s=m_visionEngine->captureScreenshot(&e); return detectRoleOnImage(role,s);
}
bool BattleEngine::clickRole(const QString &role,bool required,int retries,double delay) {
    if(!m_assetLibrary || m_assetLibrary->assetsForRole(role).isEmpty()) { if(required) log(QString("❌ [VISION] Role '%1' belum punya asset.").arg(roleLabel(role))); return false; }
    for(int i=0;i<std::max(1,retries);++i) {
        if(stopped()) return false; auto f=detectRole(role);
        if(f.found) { adbClick(f.x,f.y); log(QString("   🖼️ [VISION] %1 @ (%2, %3) score=%4").arg(roleLabel(role)).arg(f.x).arg(f.y).arg(f.score,0,'f',3)); return true; }
        if(i<retries-1 && !sleepInterruptible(delay)) return false;
    }
    if(recoverCocForegroundIfNeeded()) { if(!sleepInterruptible(0.5)) return false; auto f=detectRole(role); if(f.found){adbClick(f.x,f.y);return true;} }
    if(required) log(QString("❌ [VISION] %1 tidak terdeteksi di layar.").arg(roleLabel(role))); return false;
}

QJsonArray BattleEngine::attackFlow() const { return m_assetLibrary ? loadSteps(m_assetLibrary->globalPath("attack_flow.json")) : QJsonArray{}; }

QJsonArray BattleEngine::defaultAttackFlow() {
    QJsonArray steps;
    auto add=[&](const QString &action,double value=0.0){QJsonObject s;s["action"]=action;if(value>0.0)s["value"]=value;steps.append(s);};
    add("LEGACY_MASSIVE_WAVE");
    add("WAIT",4.0);
    add("LEGACY_BATTLE_LOOP");
    add("RETURN_HOME",2.0);
    return steps;
}

QJsonObject BattleEngine::geometryPreset() const {
    if(!m_assetLibrary||!m_profileManager) return {};
    return loadObject(m_assetLibrary->globalPath("resolution_geometry.json")).value("presets").toObject().value(normRes(m_profileManager->loadConfig().resolution)).toObject();
}
QVector<QPoint> BattleEngine::slotPositions() const {
    QVector<QPoint> r; auto add=[&](const QJsonArray &a){for(const auto &v:a){auto p=v.toArray();if(p.size()>=2)r.append({p.at(0).toInt(),p.at(1).toInt()});}};
    add(geometryPreset().value("slot_positions").toArray());
    if(r.isEmpty()&&m_assetLibrary) add(loadObject(m_assetLibrary->globalPath("config_slots.json")).value("slots").toArray());
    return r;
}
QSize BattleEngine::runtimeResolutionSize() const {
    QString r=m_profileManager?normRes(m_profileManager->loadConfig().resolution):QString("1920x1080"); auto p=r.split('x'); return {p.value(0).toInt(),p.value(1).toInt()};
}
QPoint BattleEngine::scaleBasePoint(int x,int y) const { auto s=runtimeResolutionSize(); return {qRound(x*s.width()/1920.0),qRound(y*s.height()/1080.0)}; }
QPoint BattleEngine::scaledStoredPoint(const QJsonArray &p,const QString &src) const {
    if(p.size()<2) return {}; double x=p.at(0).toDouble(),y=p.at(1).toDouble(); auto sp=normRes(src).split('x'); int sw=sp.value(0).toInt(),sh=sp.value(1).toInt(); auto rt=runtimeResolutionSize();
    if(sw>0&&sh>0){x=x*rt.width()/sw;y=y*rt.height()/sh;} return {qRound(x),qRound(y)};
}
QJsonObject BattleEngine::sideGeometry() const { return geometryPreset().value("deploy_centers").toObject().value(m_side).toObject(); }

QVector<QPoint> BattleEngine::generateAttackPoints(const QString &side) const {
    auto g=geometryPreset().value("deploy_centers").toObject().value(side).toObject(); auto a=g.value("troop_points").toArray(); QVector<QPoint> r;
    if(!a.isEmpty()) { QString src=g.value("troop_points_resolution").toString(normRes(m_profileManager->loadConfig().resolution)); for(const auto &v:a){auto p=v.toArray();if(p.size()>=2)r.append(scaledStoredPoint(p,src));} if(!r.isEmpty()) return r; }
    static const QHash<QString,QVector<QPoint>> base{
        {"KIRI_BAWAH",{{250,650},{350,750},{450,850}}},{"KANAN_BAWAH",{{1300,850},{1400,750},{1480,650}}},
        {"KIRI_ATAS",{{250,400},{350,300},{450,200}}},{"KANAN_ATAS",{{1350,200},{1450,300},{1520,400}}}
    };
    for(const auto &p:base.value(side)) r.append(scaleBasePoint(p.x(),p.y())); return r;
}
QPoint BattleEngine::activeBaseCenter() const {
    auto g=sideGeometry(); auto p=g.value("point").toArray();
    if(p.size()>=2) return scaledStoredPoint(p,g.value("resolution").toString(normRes(m_profileManager->loadConfig().resolution)));
    return scaleBasePoint(960,540);
}
QVector<QPoint> BattleEngine::activeSpellPoints() const {
    if(!m_profileManager || m_profileManager->loadDashboard().spellDropMode.trimmed().toUpper()!="CUSTOM_POINTS") return {};
    auto g=sideGeometry(); auto a=g.value("spell_points").toArray(); if(a.isEmpty()) return {}; QString src=g.value("spell_points_resolution").toString(normRes(m_profileManager->loadConfig().resolution)); QVector<QPoint> r;
    int n=std::min(15,(int)a.size()); for(int i=0;i<n;++i){auto p=a.at(i).toArray();if(p.size()>=2)r.append(scaledStoredPoint(p,src));} return r;
}
QPoint BattleEngine::nextSpellPoint(bool *ok) {
    auto p=activeSpellPoints(); if(p.isEmpty()){if(ok)*ok=false;return{};} if(m_spellPointSide!=m_side){m_spellPointIndex=0;m_spellPointSide=m_side;}
    int i=m_spellPointIndex%p.size(); QPoint q=p[i]; ++m_spellPointIndex; log(QString("   📍 [SPELL POINT] %1/%2 -> (%3, %4)").arg(i+1).arg(p.size()).arg(q.x()).arg(q.y())); if(ok)*ok=true; return q;
}
QPoint BattleEngine::attackCentroid() const {
    if(m_attackPoints.isEmpty()) return activeBaseCenter(); qint64 x=0,y=0; for(auto p:m_attackPoints){x+=p.x();y+=p.y();} return {(int)(x/m_attackPoints.size()),(int)(y/m_attackPoints.size())};
}
QPoint BattleEngine::randomDeployPoint() {
    if(m_attackPoints.isEmpty()) return attackCentroid();
    if(m_deployBag.isEmpty()) { m_deployBag=m_attackPoints; for(int i=m_deployBag.size()-1;i>0;--i)m_deployBag.swapItemsAt(i,QRandomGenerator::global()->bounded(i+1)); if(m_hasLastDeployPoint&&m_deployBag.size()>1&&m_deployBag.last()==m_lastDeployPoint)m_deployBag.swapItemsAt(m_deployBag.size()-1,m_deployBag.size()-2); }
    QPoint p=m_deployBag.takeLast();m_lastDeployPoint=p;m_hasLastDeployPoint=true;return p;
}
void BattleEngine::initializeAttack() {
    QStringList sides{"KIRI_BAWAH","KANAN_BAWAH","KIRI_ATAS","KANAN_ATAS"};m_side=sides[QRandomGenerator::global()->bounded(static_cast<int>(sides.size()))];m_attackPoints=generateAttackPoints(m_side);m_deployBag.clear();m_hasLastDeployPoint=false;m_spellPointIndex=0;m_spellPointSide=m_side;
    auto c=activeBaseCenter();log(QString("   [STRATEGY] Sisi Terpilih: %1 | Base Center: (%2, %3)").arg(m_side).arg(c.x()).arg(c.y()));
}

QString BattleEngine::lineupType(const LineupItem &item) const { QString t=item.type.trimmed().toUpper(); if(t=="TROOP"||t=="HERO"||t=="SPELL")return t; QString c=item.category.toLower(); return c=="heroes"?"HERO":(c=="spells"?"SPELL":"TROOP"); }
int BattleEngine::findLineupIndexByAsset(const QString &id) const { if(!m_profileManager)return-1;auto l=m_profileManager->loadLineup();for(int i=0;i<l.size();++i)if(l[i].assetId==id)return i;return-1; }
QPoint BattleEngine::fallbackSlotPosition(int index) const { auto s=slotPositions();if(index>=0&&index<s.size())return s[index];auto r=runtimeResolutionSize();double sx=r.width()/1920.0,sy=r.height()/1080.0;return{qRound(247*sx)+index*qRound(140*sx),qRound(956*sy)}; }
QPoint BattleEngine::resolveLineupPosition(
    int index,
    bool force,
    bool *ok
)
{
    if (!m_profileManager)
    {
        if (ok)
            *ok = false;

        return {};
    }

    const auto lineup =
        m_profileManager
            ->loadLineup();

    if (
        index < 0
        ||
        index >= lineup.size()
    )
    {
        if (ok)
            *ok = false;

        return {};
    }

    const LineupItem item =
        lineup[
            index
        ];

    if (
        item.assetId
            .trimmed()
            .isEmpty()
    )
    {
        if (ok)
            *ok = true;

        return fallbackSlotPosition(
            index
        );
    }

    if (force)
    {
        m_lineupPositions
            .remove(
                index
            );
    }

    if (
        !m_lineupPositions
            .contains(
                index
            )
    )
    {
        refreshLineupDetection();
    }

    if (
        m_lineupPositions
            .contains(
                index
            )
    )
    {
        if (ok)
            *ok = true;

        return
            m_lineupPositions
                .value(
                    index
                );
    }

    int duplicateTotal = 0;
    int duplicateOrdinal = 0;

    // v33.1: duplicate-slot ownership hanya berlaku untuk SPELL.
    // TROOP/HERO tetap memakai best visual match per asset dan tidak dipaksa
    // mengikuti urutan row lineup dari kiri ke kanan.
    if (lineupType(item) == "SPELL")
    {
        for (
            int row = 0;
            row < lineup.size();
            ++row
        )
        {
            if (
                lineupType(lineup[row]) != "SPELL"
                ||
                lineup[row]
                    .assetId
                    .trimmed()
                !=
                item.assetId
                    .trimmed()
            )
            {
                continue;
            }

            ++duplicateTotal;

            if (row <= index)
                duplicateOrdinal = duplicateTotal;
        }
    }

    log(
        QString(
            "   ❌ [VISION] Unit '%1' row #%2"
            "%3 tidak ditemukan di battle bar setelah 4 scan."
        )
        .arg(
            item.assetId
        )
        .arg(
            index + 1
        )
        .arg(
            duplicateTotal > 1
                ? QString(
                    " instance %1/%2"
                )
                  .arg(
                      duplicateOrdinal
                  )
                  .arg(
                      duplicateTotal
                  )
                : QString()
        )
    );

    if (ok)
        *ok = false;

    return {};
}


int BattleEngine::refreshLineupDetection()
{
    if (
        !m_profileManager
        ||
        !m_visionEngine
    )
    {
        return
            m_lineupPositions
                .size();
    }

    const auto lineup =
        m_profileManager
            ->loadLineup();

    // v33.1:
    // - TROOP/HERO: best-match per row/asset, tidak ada ownership kiri->kanan.
    // - SPELL unik: best-match biasa.
    // - Hanya SPELL dengan assetId yang muncul >1 kali yang memakai
    //   multi-match + assignment kiri->kanan.
    QHash<QString, int> duplicateSpellCount;
    QHash<QString, QVector<int>> duplicateSpellRows;
    int expected = 0;

    for (
        int index = 0;
        index < lineup.size();
        ++index
    )
    {
        const QString assetId =
            lineup[index]
                .assetId
                .trimmed();

        if (assetId.isEmpty())
            continue;

        ++expected;

        if (lineupType(lineup[index]) == "SPELL")
        {
            duplicateSpellCount[
                assetId
            ] += 1;
        }
    }

    for (
        int index = 0;
        index < lineup.size();
        ++index
    )
    {
        const QString assetId =
            lineup[index]
                .assetId
                .trimmed();

        if (
            assetId.isEmpty()
            ||
            lineupType(lineup[index]) != "SPELL"
            ||
            duplicateSpellCount.value(assetId) <= 1
        )
        {
            continue;
        }

        duplicateSpellRows[
            assetId
        ]
        .append(
            index
        );
    }

    QString error;

    for (
        int attempt = 1;
        attempt <= 4;
        ++attempt
    )
    {
        const QImage screen =
            m_visionEngine
                ->captureScreenshot(
                    &error
                );

        if (screen.isNull())
        {
            if (
                attempt < 4
                &&
                !sleepInterruptible(
                    .20
                )
            )
            {
                break;
            }

            continue;
        }

        QSet<QString> processedDuplicateSpells;

        for (
            int index = 0;
            index < lineup.size();
            ++index
        )
        {
            if (
                m_lineupPositions
                    .contains(
                        index
                    )
            )
            {
                continue;
            }

            const LineupItem item =
                lineup[
                    index
                ];

            const QString assetId =
                item.assetId
                    .trimmed();

            if (assetId.isEmpty())
                continue;

            const bool duplicateSpell =
                lineupType(item) == "SPELL"
                &&
                duplicateSpellCount.value(
                    assetId
                ) > 1;

            if (!duplicateSpell)
            {
                const VisionMatch match =
                    m_visionEngine
                        ->detectAssetOnImage(
                            assetId,
                            screen,
                            nullptr,
                            "battle_bar"
                        );

                if (!match.found)
                    continue;

                const QPoint point(
                    match.x,
                    match.y
                );

                m_lineupPositions[
                    index
                ]
                =
                    point;

                log(
                    QString(
                        "   👁️ [VISION] %1 row #%2 @ (%3, %4) (%5)"
                    )
                    .arg(
                        assetId
                    )
                    .arg(
                        index + 1
                    )
                    .arg(
                        point.x()
                    )
                    .arg(
                        point.y()
                    )
                    .arg(
                        match.score,
                        0,
                        'f',
                        3
                    )
                );

                continue;
            }

            if (
                processedDuplicateSpells
                    .contains(
                        assetId
                    )
            )
            {
                continue;
            }

            processedDuplicateSpells.insert(
                assetId
            );

            const QVector<int> rows =
                duplicateSpellRows
                    .value(
                        assetId
                    );

            bool allRowsResolved = true;

            for (
                const int row :
                rows
            )
            {
                if (
                    !m_lineupPositions
                        .contains(
                            row
                        )
                )
                {
                    allRowsResolved = false;
                    break;
                }
            }

            if (allRowsResolved)
                continue;

            const QVector<VisionMatch> matches =
                m_visionEngine
                    ->detectAssetMatchesOnImage(
                        assetId,
                        screen,
                        nullptr,
                        "battle_bar",
                        rows.size()
                    );

            const int assignCount =
                qMin(
                    rows.size(),
                    matches.size()
                );

            for (
                int ordinal = 0;
                ordinal < assignCount;
                ++ordinal
            )
            {
                const int row =
                    rows[
                        ordinal
                    ];

                if (
                    m_lineupPositions
                        .contains(
                            row
                        )
                )
                {
                    continue;
                }

                const VisionMatch match =
                    matches[
                        ordinal
                    ];

                if (!match.found)
                    continue;

                const QPoint point(
                    match.x,
                    match.y
                );

                m_lineupPositions[
                    row
                ]
                =
                    point;

                log(
                    QString(
                        "   👁️ [VISION] %1 row #%2 spell duplicate %3/%4 @ (%5, %6) (%7)"
                    )
                    .arg(
                        assetId
                    )
                    .arg(
                        row + 1
                    )
                    .arg(
                        ordinal + 1
                    )
                    .arg(
                        rows.size()
                    )
                    .arg(
                        point.x()
                    )
                    .arg(
                        point.y()
                    )
                    .arg(
                        match.score,
                        0,
                        'f',
                        3
                    )
                );
            }
        }

        const int found =
            m_lineupPositions
                .size();

        if (found >= expected)
            break;

        if (attempt < 4)
        {
            log(
                QString(
                    "   ↻ [VISION] Initial lineup slots %1/%2 terdeteksi. Retry frame %3/4..."
                )
                .arg(
                    found
                )
                .arg(
                    expected
                )
                .arg(
                    attempt + 1
                )
            );

            if (
                !sleepInterruptible(
                    .20
                )
            )
            {
                break;
            }
        }
    }

    return
        m_lineupPositions
            .size();
}

int BattleEngine::jitter(int spread) const { spread=std::max(0,spread);return spread?QRandomGenerator::global()->bounded(spread*2+1)-spread:0; }
bool BattleEngine::testDropValid(int x,int y) { adbSwipePress(x,y,100);QThread::msleep(20);return !(m_assetLibrary&&!m_assetLibrary->assetsForRole("warning_red").isEmpty()&&detectRole("warning_red").found); }

bool BattleEngine::deployMassiveCombinedWave()
{
    if (!m_profileManager) return false;
    log("   [DEPLOY] Menyiapkan Legacy Massive Wave (paced)...");
    m_firstDropMs = 0;
    if (m_attackPoints.isEmpty()) initializeAttack();

    bool safe = false;
    for (int attempt = 0; attempt < 3; ++attempt) {
        if (stopped()) return false;
        if (m_attackPoints.isEmpty()) break;
        const QPoint point = m_attackPoints.first();
        if (testDropValid(point.x(), point.y())) { safe = true; break; }
        log("   [WARN] Area Merah! Ganti sisi...");
        initializeAttack();
    }
    if (!safe) {
        log("   [SKIP] Gagal drop (Red Area).");
        return false;
    }

    const auto cfg = m_profileManager->loadConfig();
    const auto lineup = m_profileManager->loadLineup();
    const QJsonObject timing = AutomationConfig::normalized(cfg.automation);
    const int selectMs = static_cast<int>(AutomationConfig::number(timing,"legacy_wave_select_ms"));
    const int dropMs = static_cast<int>(AutomationConfig::number(timing,"legacy_wave_drop_ms"));
    const int groupMs = static_cast<int>(AutomationConfig::number(timing,"legacy_wave_group_ms"));
    const int groupSize = static_cast<int>(AutomationConfig::number(timing,"legacy_wave_group_size"));
    // ADB command berhasil berarti perintah terkirim, bukan konfirmasi drop dari game.
    log(QString("   [WAVE] Pacing select=%1ms, drop=%2ms, grup=%3ms, %4 drop/grup.")
            .arg(selectMs).arg(dropMs).arg(groupMs).arg(groupSize));

    const auto pause = [this](int ms) -> bool {
        return sleepInterruptible(ms / 1000.0);
    };
    const auto tap = [this](const QPoint &pos, const QString &stage) -> bool {
        if (stopped()) return false;
        if (adbClick(pos.x(),pos.y())) return true;
        if (!stopped()) log(QString("   [WAVE] ADB tap gagal pada %1. Hentikan wave tanpa retry buta.").arg(stage));
        return false;
    };
    const auto markFirstDrop = [this]() {
        if (m_firstDropMs == 0)
            m_firstDropMs = QDateTime::currentMSecsSinceEpoch();
    };

    struct Remaining { int index; int count; int sent = 0; };
    QVector<Remaining> troops;
    for (int i = 0; i < lineup.size(); ++i) {
        if (lineupType(lineup[i]) == "TROOP") {
            troops.append({i, std::max(0,lineup[i].qty + cfg.extraClick), 0});
        }
    }
    int totalSent = 0;
    bool remaining = true;
    while (remaining) {
        remaining = false;
        for (auto &troop : troops) {
            if (stopped()) return false;
            if (troop.count <= 0) continue;
            remaining = true;
            bool found = false;
            const QPoint slot = resolveLineupPosition(troop.index,false,&found);
            if (!found) {
                log(QString("   [WAVE] Slot troop row #%1 tidak ditemukan, %2 drop tidak dikirim.")
                        .arg(troop.index+1).arg(troop.count));
                troop.count = 0;
                continue;
            }
            if (!tap(slot,QString("select troop row #%1").arg(troop.index+1)) || !pause(selectMs))
                return false;
            const int batch = std::min(troop.count,groupSize);
            for (int i=0; i<batch; ++i) {
                if (stopped()) return false;
                const QPoint point=randomDeployPoint();
                const QPoint target(point.x()+jitter(25),point.y()+jitter(25));
                if (!tap(target,QString("drop troop row #%1").arg(troop.index+1)))
                    return false;
                markFirstDrop();
                ++totalSent;
                ++troop.sent;
                --troop.count;
                if (!pause(dropMs)) return false;
            }
            if (!pause(groupMs)) return false;
        }
    }

    // Hero tetap dikirim setelah pasukan seperti Legacy Massive Wave sebelumnya.
    // Dua drop hero merupakan perilaku baseline yang sudah ada sebelumnya.
    const QPoint center = attackCentroid();
    int heroTaps=0;
    for (int i=0; i<lineup.size(); ++i) {
        if (stopped()) return false;
        if (lineupType(lineup[i]) != "HERO") continue;
        bool found = false;
        const QPoint slot = resolveLineupPosition(i,false,&found);
        if (!found) {
            log(QString("   [WAVE] Slot hero row #%1 tidak ditemukan, dilewati.").arg(i+1));
            continue;
        }
        if (!tap(slot,QString("select hero row #%1").arg(i+1)) || !pause(selectMs))
            return false;
        if (!tap(center,QString("drop hero row #%1").arg(i+1))) return false;
        markFirstDrop();
        ++heroTaps;
        if (!pause(dropMs)) return false;
        if (!tap(QPoint(center.x()+10,center.y()+10),QString("second hero drop row #%1").arg(i+1)))
            return false;
        ++heroTaps;
        if (!pause(groupMs)) return false;
    }

    if (m_firstDropMs == 0) {
        log("   [WAVE] Tidak ada drop yang berhasil dikirim. Battle tidak dianggap mulai.");
        return false;
    }
    log(QString("   [WAVE] Selesai mengirim %1 tap pasukan + %2 tap hero (belum verifikasi game).")
            .arg(totalSent).arg(heroTaps));
    if (m_rankMode)
        log("   [TIMER] Attack dimulai. Rank full battle: Surrender Time OFF.");
    else
        log(QString("   [TIMER] Attack dimulai. Surrender dalam %1s").arg(cfg.surrenderTime));
    return !stopped();
}

QPoint BattleEngine::flowTargetPoint(const QString &mode) { QString m=mode.toUpper();if(m=="CENTER")return attackCentroid();if(m=="BASE_CENTER")return activeBaseCenter();return randomDeployPoint(); }

double BattleEngine::spellDelayForRow(int index) const
{
    if (!m_profileManager)
        return 0.5;

    const auto lineup = m_profileManager->loadLineup();

    if (index < 0 || index >= lineup.size())
        return 0.5;

    return std::clamp(
        lineup[index].spellDelaySeconds,
        0.0,
        10.0
    );
}

bool BattleEngine::deployFlowSpell(
    int index,
    int count
)
{
    bool ok =
        false;

    // v31: posisi row spell dikunci dari initial multi-slot scan.
    // Jangan force re-detect di tengah battle karena slot duplicate yang
    // lebih awal bisa sudah habis/hilang dan menggeser ordinal visual.
    const QPoint slot =
        resolveLineupPosition(
            index,
            false,
            &ok
        );

    if (!ok)
        return false;

    const QVector<QPoint> custom =
        activeSpellPoints();

    if (!custom.isEmpty())
    {
        for (
            int i = 0;
            i < std::max(1, count);
            ++i
        )
        {
            if (stopped())
                return false;

            if (
                !handleBattlePopups() || !dispatchHeroRepeats()
            )
            {
                return false;
            }

            bool pointOk =
                false;

            const QPoint point =
                nextSpellPoint(
                    &pointOk
                );

            if (!pointOk)
                return false;

            if (
                !adbAtomicSelectAndDrop(
                    slot.x(),
                    slot.y(),
                    point.x(),
                    point.y()
                )
            )
            {
                return false;
            }

            if (!m_firstDropMs)
                m_firstDropMs =
                    QDateTime::currentMSecsSinceEpoch();

            if (
                !handleBattlePopups()
            )
            {
                return false;
            }

            noteSpellDropped();

            if (
                !handleBattlePopups()
            )
            {
                return false;
            }

            if (
                i < count - 1
                &&
                !battleSleepInterruptible(
                    spellDelayForRow(index)
                )
            )
            {
                return false;
            }
        }

        return true;
    }

    const QPoint attack =
        attackCentroid();

    const QPoint base =
        activeBaseCenter();

    const double dx =
        base.x()
        -
        attack.x();

    const double dy =
        base.y()
        -
        attack.y();

    double length =
        std::sqrt(
            dx * dx
            +
            dy * dy
        );

    if (length == 0)
        length = 1;

    const double ux =
        -dy
        /
        length;

    const double uy =
        dx
        /
        length;

    const QSize resolution =
        runtimeResolutionSize();

    const double scale =
        std::min(
            resolution.width()
            /
            1920.0,
            resolution.height()
            /
            1080.0
        );

    const int spread =
        std::max(
            45,
            qRound(
                90 * scale
            )
        );

    const int jitterAmount =
        std::max(
            4,
            qRound(
                8 * scale
            )
        );

    for (
        int i = 0;
        i < std::max(1, count);
        ++i
    )
    {
        if (stopped())
            return false;

        if (
            !handleBattlePopups() || !dispatchHeroRepeats()
        )
        {
            return false;
        }

        const double depth =
            std::min(
                .92,
                .74
                +
                i * .045
            );

        const int side =
            i == 0
                ? 0
                : (
                    i % 2
                        ? -1
                        : 1
                );

        const int x =
            static_cast<int>(
                attack.x()
                +
                dx * depth
                +
                ux * side * spread
            )
            +
            jitter(
                jitterAmount
            );

        const int y =
            static_cast<int>(
                attack.y()
                +
                dy * depth
                +
                uy * side * spread
            )
            +
            jitter(
                jitterAmount
            );

        if (
            !adbAtomicSelectAndDrop(
                slot.x(),
                slot.y(),
                x,
                y
            )
        )
        {
            return false;
        }

        if (!m_firstDropMs)
            m_firstDropMs =
                QDateTime::currentMSecsSinceEpoch();

        if (
            !handleBattlePopups()
        )
        {
            return false;
        }

        noteSpellDropped();

        if (
            !handleBattlePopups()
        )
        {
            return false;
        }

        if (
            i < count - 1
            &&
            !battleSleepInterruptible(
                spellDelayForRow(index)
            )
        )
        {
            return false;
        }
    }

    return true;
}


bool BattleEngine::deployFlowItem(
    const QString &assetId,
    int count,
    const QString &targetMode,
    int spread
)
{
    if (!m_profileManager)
        return false;

    const int index =
        findLineupIndexByAsset(
            assetId
        );

    if (index < 0) {
        log(
            QString(
                "   ❌ [FLOW] Asset '%1' tidak ada di lineup aktif."
            )
            .arg(assetId)
        );

        return false;
    }

    const auto lineup =
        m_profileManager
            ->loadLineup();

    const auto item =
        lineup[
            index
        ];

    bool positionOk =
        false;

    const QPoint slot =
        resolveLineupPosition(
            index,
            false,
            &positionOk
        );

    if (!positionOk)
        return false;

    if (count <= 0)
        count =
            item.qty;

    if (
        lineupType(item)
        ==
        "SPELL"
    )
    {
        const QString mode =
            targetMode
                .toUpper();

        if (
            !activeSpellPoints().isEmpty()
            ||
            mode
            ==
            "PATH_CENTER"
            ||
            mode
            ==
            "SIDE"
            ||
            mode
            ==
            "CENTER"
        )
        {
            return deployFlowSpell(
                index,
                count
            );
        }

        if (
            mode
            ==
            "BASE_CENTER"
        )
        {
            const QSize resolution =
                runtimeResolutionSize();

            const double scale =
                std::min(
                    resolution.width()
                    /
                    1920.0,
                    resolution.height()
                    /
                    1080.0
                );

            spread =
                std::min(
                    spread,
                    std::max(
                        10,
                        qRound(
                            28 * scale
                        )
                    )
                );
        }

        // Spell tetap satu per satu agar hero trigger dan popup watcher
        // dapat dieksekusi tepat di tengah row tanpa membuang sisa spell.
        for (
            int i = 0;
            i < std::max(1, count);
            ++i
        )
        {
            if (stopped())
                return false;

            if (
                !handleBattlePopups() || !dispatchHeroRepeats()
            )
            {
                return false;
            }

            const QPoint point =
                flowTargetPoint(
                    targetMode
                );

            if (
                !adbAtomicSelectAndDrop(
                    slot.x(),
                    slot.y(),
                    point.x()
                    +
                    jitter(spread),
                    point.y()
                    +
                    jitter(spread)
                )
            )
            {
                return false;
            }

            if (!m_firstDropMs)
                m_firstDropMs =
                    QDateTime::currentMSecsSinceEpoch();

            if (
                !handleBattlePopups()
            )
            {
                return false;
            }

            noteSpellDropped();

            if (
                !handleBattlePopups()
            )
            {
                return false;
            }

            const double spellDelay = spellDelayForRow(index);

            if (
                i < std::max(1, count) - 1
                && spellDelay > 0.0
                && !battleSleepInterruptible(spellDelay)
            )
            {
                return false;
            }
        }

        log(
            QString(
                "   ▶ [FLOW] Deploy %1 x%2 -> %3"
            )
            .arg(assetId)
            .arg(count)
            .arg(targetMode)
        );

        return true;
    }

    if (
        !handleBattlePopups() || !dispatchHeroRepeats()
    )
    {
        return false;
    }

    QStringList commands{
        QString(
            "input tap %1 %2"
        )
        .arg(
            slot.x()
        )
        .arg(
            slot.y()
        )
    };

    for (
        int i = 0;
        i < std::max(1, count);
        ++i
    )
    {
        const QPoint point =
            flowTargetPoint(
                targetMode
            );

        commands
            <<
            QString(
                "input tap %1 %2"
            )
            .arg(
                point.x()
                +
                jitter(spread)
            )
            .arg(
                point.y()
                +
                jitter(spread)
            );
    }

    if (!m_firstDropMs)
        m_firstDropMs =
            QDateTime::currentMSecsSinceEpoch();

    if (
        !adbExecuteChain(
            commands
        )
    )
    {
        return false;
    }

    if (
        !handleBattlePopups()
    )
    {
        return false;
    }

    log(
        QString(
            "   ▶ [FLOW] Deploy %1 x%2 -> %3"
        )
        .arg(assetId)
        .arg(count)
        .arg(targetMode)
    );

    return true;
}


void BattleEngine::resetHeroSkillTriggers() {
    m_spellDropCount=0;
    m_heroSkillsActivated.clear();
    m_pendingHeroSkills.clear();
    m_heroSkillClock.start();
}

bool BattleEngine::tapHeroSkill(HeroSkillSequence &skill)
{
    if (stopped() || !m_battleRunning) return false;
    if (!adbClick(skill.slot.x(), skill.slot.y())) {
        log(QString("   [HERO SKILL] %1: ADB click %2/%3 failed. Sequence stopped.")
            .arg(skill.id).arg(skill.sent + 1).arg(skill.total));
        return false;
    }

    // A partial sequence must never be replayed by another trigger.
    ++skill.sent;
    if (skill.sent == 1) m_heroSkillsActivated.insert(skill.id);
    // Measure from the successful tap, so a slow gesture or popup cannot
    // cause several overdue clicks to be sent back-to-back.
    skill.nextMs = m_heroSkillClock.elapsed() + skill.intervalMs;
    log(QString("   ✦ [HERO SKILL] %1 @ (%2, %3) [%4] click %5/%6")
        .arg(skill.id).arg(skill.slot.x()).arg(skill.slot.y())
        .arg(skill.reason).arg(skill.sent).arg(skill.total));
    return true;
}

bool BattleEngine::dispatchHeroRepeats()
{
    if (stopped() || !m_battleRunning) {
        m_pendingHeroSkills.clear();
        return !stopped();
    }
    if (m_handlingBattlePopup || m_pendingHeroSkills.isEmpty()) return true;

    // Each hero has an independent deadline. A failed repeat cancels only
    // that hero's remaining clicks, not the spell row or other heroes.
    for (qsizetype i = 0; i < m_pendingHeroSkills.size(); ) {
        auto &skill = m_pendingHeroSkills[i];
        if (m_heroSkillClock.elapsed() >= skill.nextMs) {
            if (!tapHeroSkill(skill) || skill.sent == skill.total) {
                m_pendingHeroSkills.removeAt(i);
                if (stopped()) return false;
                continue;
            }
        }
        ++i;
    }
    return !stopped();
}

bool BattleEngine::activateHeroNow(const QString &assetId,const QString &reason) {
    const QString id=assetId.trimmed();
    if(id.isEmpty())return false;
    if(m_heroSkillsActivated.contains(id)){
        log(QString("   ↪ [HERO SKILL] %1 sudah aktif. Skip trigger duplikat.").arg(id));
        return true;
    }
    int idx=findLineupIndexByAsset(id);
    if(idx<0){log(QString("   ❌ [FLOW] Hero '%1' tidak ada di lineup.").arg(id));return false;}
    auto lineup=m_profileManager->loadLineup();
    if(idx>=lineup.size()||lineupType(lineup[idx])!="HERO"){
        log(QString("   ❌ [HERO SKILL] Asset '%1' bukan HERO.").arg(id));
        return false;
    }
    const auto &hero = lineup[idx];
    const int clicks = qBound(1, hero.heroSkillClicks, 10);
    const double delay = qBound(0.0, hero.heroSkillDelaySeconds, 10.0);
    bool ok = false;
    const QPoint slot = resolveLineupPosition(idx, false, &ok);
    if (!ok) return false;
    HeroSkillSequence skill{id, reason, slot, clicks, qRound64(delay * 1000.0)};
    if (!tapHeroSkill(skill)) return false;
    if (clicks > 1) m_pendingHeroSkills.append(skill);
    return !stopped();
}

void BattleEngine::noteSpellDropped() {
    ++m_spellDropCount;
    log(QString("   ✨ [SPELL COUNT] %1 spell sudah turun.").arg(m_spellDropCount));
    if(!m_profileManager)return;

    const auto lineup=m_profileManager->loadLineup();
    for(const auto &item:lineup){
        if(lineupType(item)!="HERO"||item.assetId.trimmed().isEmpty())continue;
        const int trigger=std::max(0,item.heroSkillAfterSpells);
        if(trigger<=0||m_heroSkillsActivated.contains(item.assetId))continue;
        if(m_spellDropCount<trigger)continue;
        log(QString("   ⚡ [HERO SKILL] Trigger %1: setelah %2 spell.").arg(item.assetId).arg(trigger));
        activateHeroNow(item.assetId,QString("AUTO AFTER %1 SPELL").arg(trigger));
    }
}

bool BattleEngine::activateFlowHero(const QString &assetId) {
    int idx=findLineupIndexByAsset(assetId);if(idx<0){log(QString("   ❌ [FLOW] Hero '%1' tidak ada di lineup.").arg(assetId));return false;}
    auto lineup=m_profileManager->loadLineup();if(idx>=lineup.size())return false;auto item=lineup[idx];
    if(m_heroSkillsActivated.contains(item.assetId)){
        log(QString("   ↪ [FLOW] HERO_SKILL %1 sudah dijalankan oleh trigger spell. Skip.").arg(item.assetId));
        return true;
    }
    const int trigger=std::max(0,item.heroSkillAfterSpells);
    if(trigger>0&&m_spellDropCount<trigger){
        log(QString("   ⏳ [FLOW] HERO_SKILL %1 ditunda sampai spell %2 (sekarang %3).").arg(item.assetId).arg(trigger).arg(m_spellDropCount));
        return true;
    }
    return activateHeroNow(item.assetId,trigger>0?QString("SPELL THRESHOLD %1").arg(trigger):QString("ATTACK FLOW"));
}

bool BattleEngine::clickFlowAsset(const QString &assetId) { QString e;auto f=m_visionEngine->detectAsset(assetId,&e,"full");if(!f.found){log(QString("   ❌ [FLOW] UI asset '%1' tidak ditemukan.").arg(assetId));return false;}return adbClick(f.x,f.y); }


void BattleEngine::loadBattlePopupConfig()
{
    m_battlePopupEnabled = false;
    m_handlingBattlePopup = false;
    m_battlePopupWatchers = QJsonArray();
    m_battlePopupLastClickMs.clear();
    m_battlePopupClock.start();
    m_battlePopupNextScanMs = 0;
    m_battlePopupIntervalMs = qRound64(policy("battle_popup_interval") * 1000.0);

    if (!m_assetLibrary)
        return;

    const QJsonObject root = BattlePopupStore::load(
        m_assetLibrary->globalPath("battle_popup_watchers.json"));
    m_battlePopupEnabled = BattlePopupStore::enabled(root);
    if (!m_battlePopupEnabled) return;

    const auto configured = BattlePopupStore::watchers(root);
    // Assets and Tools are locked while a runtime is running. Keep only usable
    // watchers in the battle snapshot, so empty/disabled lists never capture.
    for (const auto &value : configured) {
        if (!value.isObject()) continue;
        const auto watcher = value.toObject();
        const QString id = watcher.value("id").toString().trimmed();
        const QString role = watcher.value("role").toString().trimmed();
        if (!watcher.value("enabled").toBool(true) || id.isEmpty() || role.isEmpty()) continue;
        const auto assets = m_assetLibrary->assetsForRole(role);
        if (std::any_of(assets.cbegin(), assets.cend(),
                        [](const VisualAsset &asset) { return asset.enabled; }))
            m_battlePopupWatchers.append(watcher);
    }
    log(QString("   [BATTLE POPUP] Watcher aktif: %1/%2 popup siap. Interval scan %3s.")
        .arg(m_battlePopupWatchers.size()).arg(configured.size())
        .arg(m_battlePopupIntervalMs / 1000.0, 0, 'f', 1));
}

bool BattleEngine::handleBattlePopups()
{
    if (stopped() || !m_battleRunning || !m_battlePopupEnabled ||
        m_battlePopupWatchers.isEmpty() || !m_assetLibrary || !m_visionEngine)
        return !stopped();
    if (m_handlingBattlePopup || !m_battlePopupClock.isValid()) return true;

    // Cheap gate shared by ALL deployment/wait callers. The clock and deadline
    // belong to this BattleEngine, never to another emulator/runtime.
    if (m_battlePopupClock.elapsed() < m_battlePopupNextScanMs) return true;
    const auto eligible = [this](const QJsonObject &watcher, qint64 now) {
        const auto id = watcher.value("id").toString().trimmed();
        const auto last = m_battlePopupLastClickMs.value(id, -1);
        const double cooldown = qBound(0.0, num(watcher.value("cooldown"), 2.0), 60.0);
        return last < 0 || now - last >= qRound64(cooldown * 1000.0);
    };
    const auto anyEligible = [&]() {
        const auto now = m_battlePopupClock.elapsed();
        for (const auto &value : m_battlePopupWatchers)
            if (eligible(value.toObject(), now)) return true;
        return false;
    };
    if (!anyEligible()) return true;

    m_handlingBattlePopup = true;
    struct Guard {
        bool &handling;
        QElapsedTimer &clock;
        qint64 &nextScan;
        qint64 interval;
        ~Guard() {
            // Cool down AFTER the scan/chain completes, including capture errors.
            // A slow screenshot cannot cause back-to-back expensive scans.
            nextScan = clock.elapsed() + interval;
            handling = false;
        }
    } guard{m_handlingBattlePopup, m_battlePopupClock,
            m_battlePopupNextScanMs, m_battlePopupIntervalMs};

    constexpr int MaxConsecutiveActions = 10;
    int handled = 0;
    while (handled < MaxConsecutiveActions && !stopped() && m_battleRunning) {
        if (!anyEligible()) return !stopped();
        QString error;
        const QImage screen = m_visionEngine->captureScreenshot(&error);
        if (screen.isNull()) {
            log(QString("   [BATTLE POPUP] Screenshot gagal: %1")
                .arg(error.isEmpty() ? QString("unknown") : error));
            // Watcher failure alone must not abort a battle.
            return !stopped();
        }
        bool foundAny = false;
        const auto now = m_battlePopupClock.elapsed();
        for (const auto &value : m_battlePopupWatchers) {
            if (stopped()) return false;
            const auto watcher = value.toObject();
            if (!eligible(watcher, now)) continue;
            const auto id = watcher.value("id").toString().trimmed();
            const auto role = watcher.value("role").toString().trimmed();
            const auto name = watcher.value("name").toString(role);
            const VisionMatch match = detectRoleOnImage(role, screen);
            if (!match.found) continue;
            if (stopped()) return false;
            if (!adbClick(match.x, match.y)) {
                log(QString("   [BATTLE POPUP] Gagal klik '%1'.").arg(name));
                return false;
            }
            m_battlePopupLastClickMs[id] = m_battlePopupClock.elapsed();
            ++handled;
            if (m_recoveryAction) m_recoveryAction();
            foundAny = true;
            log(QString("   [BATTLE POPUP] %1 @ (%2, %3) score=%4 priority=%5")
                .arg(name).arg(match.x).arg(match.y).arg(match.score, 0, 'f', 3).arg(match.variantPriority));
            const double wait = qBound(0.0, num(watcher.value("after_click_wait"), 0.65), 10.0);
            if (wait > 0.0 && !sleepInterruptible(wait)) return false;
            // A successful click invalidates this frame. Check chained popups
            // with a fresh screenshot, bypassing the normal scan interval.
            break;
        }
        if (!foundAny) return !stopped();
    }
    if (handled >= MaxConsecutiveActions)
        log("   [BATTLE POPUP] Guard 10 aksi tercapai. Scan dihentikan sementara untuk mencegah loop klik.");
    return !stopped();
}

bool BattleEngine::battleSleepInterruptible(double seconds)
{
    const qint64 total = qRound64(std::max(0.0, seconds) * 1000.0);
    QElapsedTimer elapsed;
    elapsed.start();
    // Count capture/matching time within the existing delay, not on top of it.
    // A real popup's after-click wait still runs in handleBattlePopups().
    while (elapsed.elapsed() < total) {
        if (stopped()) return false;
        if (m_battleRunning && !handleBattlePopups()) return false;
        if (!dispatchHeroRepeats()) return false;
        const qint64 remaining = total - elapsed.elapsed();
        if (remaining <= 0) break;
        qint64 chunk = std::min<qint64>(250, remaining);
        if (!m_handlingBattlePopup && !m_pendingHeroSkills.isEmpty()) {
            const qint64 now = m_heroSkillClock.elapsed();
            for (const auto &skill : std::as_const(m_pendingHeroSkills))
                chunk = std::min(chunk, skill.nextMs - now);
            if (chunk <= 0) continue;
        }
        if (!sleepInterruptible(chunk / 1000.0)) return false;
    }
    // Do not add one last blocking scan after the requested wait has expired.
    return !stopped();
}

bool BattleEngine::surrenderBattle() {
    m_pendingHeroSkills.clear();
    log("   [FLOW] Mencari End Battle / Surrender...");QString e;auto screen=m_visionEngine->captureScreenshot(&e);
    if(!screen.isNull()&&m_assetLibrary&&!m_assetLibrary->assetsForRole("end_confirm").isEmpty()){auto c=detectRoleOnImage("end_confirm",screen);if(c.found){adbClick(c.x,c.y);log(QString("   🖼️ [VISION] End Battle Confirm Button @ (%1, %2) score=%3").arg(c.x).arg(c.y).arg(c.score,0,'f',3));sleepInterruptible(2);m_battleRunning=false;return true;}}
    QString selectedRole;VisionMatch selected;
    for(int attempt=0;attempt<3;++attempt){screen=m_visionEngine->captureScreenshot(&e);if(!screen.isNull()){for(const QString &r:QStringList{"end_battle","surrender"}){if(!m_assetLibrary||m_assetLibrary->assetsForRole(r).isEmpty())continue;auto f=detectRoleOnImage(r,screen);if(f.found&&(!selected.found||f.score>selected.score)){selected=f;selectedRole=r;}}}if(selected.found)break;if(attempt<2&&!sleepInterruptible(.35))return false;}
    if(!selected.found){log("   ❌ [FLOW] End Battle / Surrender tidak terdeteksi. Akan dicoba lagi.");return false;}adbClick(selected.x,selected.y);log(QString("   🖼️ [VISION] %1 @ (%2, %3) score=%4").arg(roleLabel(selectedRole)).arg(selected.x).arg(selected.y).arg(selected.score,0,'f',3));if(!sleepInterruptible(1.2))return false;
    if(!clickRole("end_confirm",true,8,.45)){log("   ❌ [FLOW] End Battle Confirm belum terdeteksi. Akan dicoba lagi.");return false;}sleepInterruptible(2);m_battleRunning=false;return true;
}


bool BattleEngine::handleRankForwardAfter120(
    qint64 nowMs,
    qint64 battleStartMs
)
{
    if (
        !m_rankMode
        ||
        m_rankForwardClicked
        ||
        stopped()
    )
    {
        return !stopped();
    }

    const qint64 timerOrigin =
        m_firstDropMs > 0
            ? m_firstDropMs
            : battleStartMs;

    if (
        timerOrigin <= 0
        ||
        nowMs - timerOrigin < static_cast<qint64>(policy("rank_forward")*1000)
    )
    {
        return true;
    }

    if (
        !m_assetLibrary
        ||
        m_assetLibrary
            ->assetsForRole("forward")
            .isEmpty()
    )
    {
        if (!m_rankForwardMissingLogged)
        {
            log(
                "[RANK] Forward Button belum diset. Lanjut battle sampai selesai."
            );
            m_rankForwardMissingLogged = true;
        }

        return true;
    }

    const VisionMatch forward =
        detectRole("forward");

    if (!forward.found)
        return true;

    log(
        QString(
            "[RANK] Timer Forward tercapai. Button @ (%1, %2) score=%3"
        )
        .arg(forward.x)
        .arg(forward.y)
        .arg(forward.score, 0, 'f', 3)
    );

    if (!adbClick(forward.x, forward.y))
    {
        log(
            "   ⚠️ [RANK] Forward Button terdeteksi tetapi tap ADB gagal. Akan dicek lagi."
        );
        return true;
    }

    m_rankForwardClicked = true;

    if (!battleSleepInterruptible(.75))
        return false;

    log(
        "   ✅ [RANK] Forward Button diklik. Battle tetap dilanjutkan sampai selesai."
    );

    return !stopped();
}

void BattleEngine::monitorDynamicBattle()
{
    if (!m_profileManager)
        return;

    const qint64 start =
        QDateTime::currentMSecsSinceEpoch();

    const qint64 limit =
        static_cast<qint64>(
            m_profileManager
                ->loadConfig()
                .surrenderTime
        )
        *
        1000;

    int fails = 0;

    while (
        m_battleRunning
        &&
        !stopped()
    )
    {
        if (!handleBattlePopups())
            break;

        const qint64 now =
            QDateTime::currentMSecsSinceEpoch();

        if (
            m_rankMode
            &&
            !handleRankForwardAfter120(
                now,
                start
            )
        )
        {
            break;
        }

        if (
            !m_rankMode
            &&
            now - start > 180000
        ) {
            m_battleRunning = false;
            break;
        }

        if (
            m_assetLibrary
            &&
            !m_assetLibrary
                ->assetsForRole(
                    "return_home"
                )
                .isEmpty()
            &&
            detectRole(
                "return_home"
            )
            .found
        )
        {
            log(
                "   [FLOW] Battle selesai."
            );

            m_battleRunning =
                false;

            break;
        }

        if (
            !m_rankMode
            &&
            m_firstDropMs
            &&
            now - m_firstDropMs
            >=
            limit
        )
        {
            if (surrenderBattle())
                break;

            if (++fails >= 3) {
                log(
                    "   ⚠️ [FLOW] End Battle / Surrender gagal 3x. Lanjut cari Return Home."
                );

                m_battleRunning =
                    false;

                break;
            }

            if (
                !battleSleepInterruptible(
                    .75
                )
            )
            {
                break;
            }

            continue;
        }

        if (
            !battleSleepInterruptible(
                .5
            )
        )
        {
            break;
        }
    }
}


double BattleEngine::policy(const char *key) const {
    return AutomationConfig::number(m_profileManager?m_profileManager->loadConfig().automation:QJsonObject{},QString::fromLatin1(key));
}
void BattleEngine::runEventAfterReturnHome() {
    if(!m_profileManager||!m_profileManager->loadDashboard().eventAfterReturnHome)return;
    const auto config=AutomationConfig::normalized(m_profileManager->loadConfig().automation);
    const auto steps=config.value("event_steps").toArray();QString error;
    if(!config.value("event_steps").isArray()||!AutomationConfig::validateSteps(steps,false,&error)){log("[EVENT] Flow tidak valid: "+error);return;}
    for(const auto &v:steps) {
        if(stopped())return;const auto s=v.toObject();const auto action=s.value("action").toString();bool ok=false;
        if(action=="WAIT")ok=sleepInterruptible(s.value("value").toDouble());
        else if(action=="CLICK_ROLE") {
            const auto f=detectRole(s.value("role").toString());ok=f.found&&!stopped()&&adbClick(f.x,f.y);
        } else if(action=="CLICK_ASSET")ok=!stopped()&&clickFlowAsset(s.value("asset_id").toString());
        else if(action=="ADB_BACK")ok=!stopped()&&adbCommand({"shell","input","keyevent","4"});
        else if(ScrollStep::isScroll(action))ok=adbScrollStep(s);
        if(!ok) {
            if(stopped())return;
            if(s.value("optional").toBool(false)){log("[EVENT] Langkah opsional dilewati: "+action);continue;}
            log("[EVENT] Langkah gagal, flow dihentikan: "+action);return;
        }
    }
}
bool BattleEngine::returnHomeAfterBattle(double delay)
{
    m_pendingHeroSkills.clear();
    if (!sleepInterruptible(delay)) return false;
    if (clickRole("return_home",true,5,.5)) {
        log("   -> Loading Home...");
        if (!sleepInterruptible(policy("home_wait"))) return false;
        runEventAfterReturnHome();
        return true;
    }
    log("   ❌ Return Home tidak ditemukan. Tidak ada fallback koordinat.");
    return false;
}

bool BattleEngine::runDynamicAttack(
    const QJsonArray &flow
)
{
    if (!m_profileManager)
        return false;

    log(
        "\n>>> DYNAMIC VISUAL ATTACK <<<"
    );

    status(
        "DYNAMIC ATTACK"
    );

    initializeAttack();

    m_lineupPositions.clear();
    resetHeroSkillTriggers();

    m_firstDropMs =
        0;

    m_battleRunning =
        true;

    if (
        !handleBattlePopups()
    )
    {
        return false;
    }

    log(
        QString(
            "   [VISION] %1 lineup asset terdeteksi sebelum flow dimulai."
        )
        .arg(
            refreshLineupDetection()
        )
    );

    bool returnHomeHandled =
        false;

    const auto lineup =
        m_profileManager
            ->loadLineup();

    for (
        int i = 0;
        i < flow.size();
        ++i
    )
    {
        if (stopped())
            break;

        if (
            m_battleRunning
            &&
            !handleBattlePopups()
        )
        {
            return false;
        }

        const QJsonObject step =
            flow
                .at(i)
                .toObject();

        const QString action =
            step
                .value("action")
                .toString()
                .trimmed()
                .toUpper();

        const QString assetId =
            step
                .value("asset_id")
                .toString()
                .trimmed();

        const QString rawTarget =
            step
                .value("target_mode")
                .toString()
                .trimmed()
                .toUpper();

        if (
            !m_battleRunning
            &&
            action
            !=
            "RETURN_HOME"
        )
        {
            break;
        }

        log(
            QString(
                "   [FLOW %1] %2"
            )
            .arg(
                i + 1,
                2,
                10,
                QLatin1Char('0')
            )
            .arg(action)
        );

        bool ok =
            true;

        if (
            action
            ==
            "LEGACY_MASSIVE_WAVE"
        )
        {
            ok =
                beginLegacyWavePhase();
        }
        else if (
            action
            ==
            "LEGACY_BATTLE_LOOP"
        )
        {
            ok =
                runLegacyBattleLoopPhase();
        }
        else if (
            action
            ==
            "RETURN_HOME"
        )
        {
            returnHomeHandled =
                true;

            ok =
                returnHomeAfterBattle(
                    num(
                        step
                            .value("value"),
                        1.5
                    )
                );
        }
        else if (
            action
            ==
            "WAIT"
        )
        {
            ok =
                battleSleepInterruptible(
                    num(
                        step
                            .value("value"),
                        num(
                            step
                                .value("seconds"),
                            1
                        )
                    )
                );
        }
        else if (
            action
            ==
            "ZOOM_OUT"
        )
        {
            ok =
                zoomOutFlow(
                    static_cast<int>(
                        num(
                            step
                                .value("value"),
                            6
                        )
                    )
                );
        }
        else if (ScrollStep::isScroll(action))
        {
            ok = adbScrollStep(step);
        }
        else if (
            action
            ==
            "DEPLOY"
        )
        {
            ok =
                deployFlowItem(
                    assetId,
                    static_cast<int>(
                        num(
                            step
                                .value("value"),
                            num(
                                step
                                    .value("count"),
                                0
                            )
                        )
                    ),
                    rawTarget.isEmpty()
                        ? QString("SIDE")
                        : rawTarget
                );
        }
        else if (
            action
            ==
            "HERO_SKILL"
        )
        {
            ok =
                activateFlowHero(
                    assetId
                );
        }
        else if (
            action
            ==
            "CLICK_ASSET"
        )
        {
            ok =
                clickFlowAsset(
                    assetId
                );
        }
        else if (
            action
            ==
            "REFRESH_LINEUP"
        )
        {
            refreshLineupDetection();
        }
        else if (
            action
            ==
            "SURRENDER"
        )
        {
            if (m_rankMode)
            {
                log(
                    "   [RANK] SURRENDER step dilewati. Mode Rank selalu battle sampai selesai."
                );
            }
            else
            {
                ok =
                    surrenderBattle();
            }
        }
        else if (
            action
            ==
            "DEPLOY_ALL_TROOPS"
            ||
            action
            ==
            "DEPLOY_ALL_HEROES"
            ||
            action
            ==
            "DEPLOY_ALL_SPELLS"
        )
        {
            const QString wanted =
                action
                ==
                "DEPLOY_ALL_TROOPS"
                    ? "TROOP"
                    : (
                        action
                        ==
                        "DEPLOY_ALL_HEROES"
                            ? "HERO"
                            : "SPELL"
                    );

            QString target =
                rawTarget;

            if (target.isEmpty()) {
                target =
                    wanted
                    ==
                    "HERO"
                        ? QString("CENTER")
                        : (
                            wanted
                            ==
                            "SPELL"
                                ? QString("PATH_CENTER")
                                : QString("SIDE")
                        );
            }

            for (
                const auto &item
                :
                lineup
            )
            {
                if (
                    lineupType(item)
                    !=
                    wanted
                    ||
                    item.assetId.isEmpty()
                )
                {
                    continue;
                }

                if (
                    !deployFlowItem(
                        item.assetId,
                        wanted
                            ==
                            "HERO"
                                ? 1
                                : item.qty,
                        target
                    )
                )
                {
                    ok =
                        false;

                    break;
                }

                if (
                    m_battleRunning
                    &&
                    !handleBattlePopups()
                )
                {
                    ok =
                        false;

                    break;
                }
            }
        }
        else
        {
            log(
                QString(
                    "   ⚠️ [FLOW] Action '%1' belum dikenal, dilewati."
                )
                .arg(action)
            );
        }

        if (!ok)
            return false;

        if (
            m_battleRunning
            &&
            (!handleBattlePopups() || !dispatchHeroRepeats())
        )
        {
            return false;
        }
    }

    if (
        m_battleRunning
        &&
        !stopped()
    )
    {
        monitorDynamicBattle();
    }

    if (stopped())
        return false;

    if (returnHomeHandled)
        return true;

    return returnHomeAfterBattle(
        1.5
    );
}


bool BattleEngine::deploySpellPacedAtomic(
    int index,
    int count
)
{
    if (stopped())
        return false;

    bool ok =
        false;

    // v31: posisi row spell dikunci dari initial multi-slot scan.
    // Jangan force re-detect di tengah battle karena slot duplicate yang
    // lebih awal bisa sudah habis/hilang dan menggeser ordinal visual.
    const QPoint slot =
        resolveLineupPosition(
            index,
            false,
            &ok
        );

    if (!ok)
        return false;

    const QVector<QPoint> custom =
        activeSpellPoints();

    if (!custom.isEmpty())
    {
        log(
            QString(
                "   [SPELL] Slot %1 (Custom Points) | Delay %2s"
            )
            .arg(index + 1)
            .arg(spellDelayForRow(index), 0, 'f', 1)
        );

        for (
            int i = 0;
            i < count;
            ++i
        )
        {
            if (stopped())
                return false;

            if (
                !handleBattlePopups() || !dispatchHeroRepeats()
            )
            {
                return false;
            }

            bool pointOk =
                false;

            const QPoint point =
                nextSpellPoint(
                    &pointOk
                );

            if (!pointOk)
                break;

            if (
                !adbAtomicSelectAndDrop(
                    slot.x(),
                    slot.y(),
                    point.x(),
                    point.y()
                )
            )
            {
                return false;
            }

            if (
                !handleBattlePopups()
            )
            {
                return false;
            }

            noteSpellDropped();

            if (
                !handleBattlePopups()
            )
            {
                return false;
            }

            const double spellDelay = spellDelayForRow(index);

            if (
                i < count - 1
                && spellDelay > 0.0
                && !battleSleepInterruptible(spellDelay)
            )
            {
                return false;
            }
        }

        return true;
    }

    const QPoint attack =
        attackCentroid();

    const QPoint base =
        activeBaseCenter();

    const double dx =
        base.x()
        -
        attack.x();

    const double dy =
        base.y()
        -
        attack.y();

    double length =
        std::sqrt(
            dx * dx
            +
            dy * dy
        );

    if (length == 0)
        length = 1;

    const double ux =
        -dy
        /
        length;

    const double uy =
        dx
        /
        length;

    const QSize resolution =
        runtimeResolutionSize();

    const double scale =
        std::min(
            resolution.width()
            /
            1920.0,
            resolution.height()
            /
            1080.0
        );

    const int spread =
        std::max(
            45,
            qRound(
                90 * scale
            )
        );

    const int jitterAmount =
        std::max(
            4,
            qRound(
                8 * scale
            )
        );

    log(
        QString(
            "   [SPELL] Slot %1 (Wave 1) | Delay %2s"
        )
        .arg(index + 1)
        .arg(spellDelayForRow(index), 0, 'f', 1)
    );

    for (
        int i = 0;
        i < count;
        ++i
    )
    {
        if (stopped())
            return false;

        if (
            !handleBattlePopups() || !dispatchHeroRepeats()
        )
        {
            return false;
        }

        const double depth =
            std::min(
                .93,
                .74
                +
                i * .03
            );

        const int side =
            i == 1
                ? -1
                : (
                    i == 2
                        ? 1
                        : (
                            i > 2
                                ? (
                                    QRandomGenerator
                                        ::global()
                                        ->bounded(2)
                                        ? 1
                                        : -1
                                )
                                : 0
                        )
                );

        const int x =
            static_cast<int>(
                attack.x()
                +
                dx * depth
                +
                ux * side * spread
            )
            +
            jitter(
                jitterAmount
            );

        const int y =
            static_cast<int>(
                attack.y()
                +
                dy * depth
                +
                uy * side * spread
            )
            +
            jitter(
                jitterAmount
            );

        if (
            !adbAtomicSelectAndDrop(
                slot.x(),
                slot.y(),
                x,
                y
            )
        )
        {
            return false;
        }

        if (
            !handleBattlePopups()
        )
        {
            return false;
        }

        noteSpellDropped();

        if (
            !handleBattlePopups()
        )
        {
            return false;
        }

        const double spellDelay = spellDelayForRow(index);

        if (
            i < count - 1
            && spellDelay > 0.0
            && !battleSleepInterruptible(spellDelay)
        )
        {
            return false;
        }
    }

    return true;
}


bool BattleEngine::beginLegacyWavePhase()
{
    if (!m_profileManager)
        return false;

    m_lineupPositions.clear();
    resetHeroSkillTriggers();

    if (
        !handleBattlePopups()
    )
    {
        return false;
    }

    if (
        !deployMassiveCombinedWave()
    )
    {
        return false;
    }

    m_battleRunning =
        true;

    m_legacySequenceStartMs =
        QDateTime::currentMSecsSinceEpoch();

    return handleBattlePopups();
}


bool BattleEngine::runLegacyBattleLoopPhase()
{
    if (!m_profileManager)
        return false;

    if (!m_battleRunning)
        m_battleRunning =
            true;

    if (
        m_legacySequenceStartMs
        <=
        0
    )
    {
        m_legacySequenceStartMs =
            QDateTime::currentMSecsSinceEpoch();
    }

    const qint64 start =
        m_legacySequenceStartMs;

    bool skill =
        false;

    int fails =
        0;

    const auto lineup =
        m_profileManager
            ->loadLineup();

    QVector<QPair<int, int>> spells;

    for (
        int i = 0;
        i < lineup.size();
        ++i
    )
    {
        if (
            lineupType(
                lineup[i]
            )
            ==
            "SPELL"
        )
        {
            spells.append(
                qMakePair(
                    i,
                    lineup[i]
                        .qty
                )
            );
        }
    }

    while (
        m_battleRunning
        &&
        !stopped()
    )
    {
        if (
            !handleBattlePopups()
        )
        {
            return false;
        }

        const qint64 now =
            QDateTime::currentMSecsSinceEpoch();

        if (
            m_rankMode
            &&
            !handleRankForwardAfter120(
                now,
                start
            )
        )
        {
            break;
        }

        if (
            !m_rankMode
            &&
            now - start
            >
            180000
        )
        {
            m_battleRunning =
                false;

            break;
        }

        const auto config =
            m_profileManager
                ->loadConfig();

        if (
            !m_rankMode
            &&
            m_firstDropMs
            &&
            now - m_firstDropMs
            >=
            static_cast<qint64>(
                config.surrenderTime
            )
            *
            1000
        )
        {
            log(
                QString(
                    "\n   [TIMER] Waktu %1s Habis! Mencari End Battle / Surrender..."
                )
                .arg(
                    config.surrenderTime
                )
            );

            if (surrenderBattle())
                break;

            if (++fails >= 3) {
                log(
                    "   ⚠️ [FLOW] End Battle / Surrender gagal 3x. Lanjut cari Return Home."
                );

                m_battleRunning =
                    false;

                break;
            }

            if (
                !battleSleepInterruptible(
                    .75
                )
            )
            {
                break;
            }

            continue;
        }

        if (
            m_assetLibrary
            &&
            !m_assetLibrary
                ->assetsForRole(
                    "return_home"
                )
                .isEmpty()
            &&
            detectRole(
                "return_home"
            )
            .found
        )
        {
            log(
                "\n   [THREAD] Battle Selesai!"
            );

            m_battleRunning =
                false;

            break;
        }

        if (
            !skill
            &&
            now - start
            >
            static_cast<qint64>(policy("legacy_hero")*1000)
        )
        {
            log(
                "\n   [THREAD] >>> AUTO SKILL ACTIVATE! <<<"
            );

            for (
                int i = 0;
                i < lineup.size();
                ++i
            )
            {
                if (
                    lineupType(
                        lineup[i]
                    )
                    ==
                    "HERO"
                    &&
                    lineup[i]
                        .heroSkillAfterSpells
                    <=
                    0
                )
                {
                    activateHeroNow(
                        lineup[i]
                            .assetId,
                        "LEGACY TIMER"
                    );
                }
            }

            skill =
                true;
        }

        double loopDelay = 0.5;

        if (!spells.isEmpty())
        {
            const auto spell = spells.takeFirst();

            if (
                !deploySpellPacedAtomic(
                    spell.first,
                    spell.second
                )
            )
            {
                if (stopped())
                    return false;

                QByteArray stateOut;
                int stateEc = -1;
                const bool adbStillConnected =
                    process(
                        adbPath(),
                        QStringList{"-s", adbDevice(), "get-state"},
                        3000,
                        &stateOut,
                        &stateEc
                    )
                    && stateEc == 0
                    && stateOut.trimmed() == "device";

                if (m_rankMode && adbStillConnected)
                {
                    log(
                        QString(
                            "   ⚠️ [RANK] Deploy spell row #%1 gagal, tetapi ADB masih connected. "
                            "Battle TIDAK dianggap selesai; lanjut monitor battle."
                        )
                        .arg(spell.first + 1)
                    );

                    // Jangan keluar ke Rank/Home Flow hanya karena satu gesture spell gagal.
                    // Row yang gagal sudah di-pop dari queue; lanjut ke row berikutnya / monitor.
                    if (!battleSleepInterruptible(.35))
                        return false;

                    continue;
                }

                return false;
            }

            // v32: jeda ke row spell berikutnya mengikuti DELAY row ini.
            loopDelay = spellDelayForRow(spell.first);
        }

        if (
            loopDelay > 0.0
            && !battleSleepInterruptible(loopDelay)
        )
        {
            break;
        }
    }

    return !stopped();
}


bool BattleEngine::runLegacyAttack()
{
    if (!m_profileManager)
        return false;

    log(
        "\n>>> ⚔️ MENYERANG (LEGACY SEQUENCE) ⚔️ <<<"
    );

    initializeAttack();

    // Watcher config sudah diload di runBattle sebelum battle dimulai.
    m_battleRunning =
        true;

    if (
        !handleBattlePopups()
    )
    {
        return false;
    }

    if (
        !beginLegacyWavePhase()
    )
    {
        return false;
    }

    log(
        "   [WAIT] Menunggu pasukan (4s)..."
    );

    if (
        !battleSleepInterruptible(
            4
        )
    )
    {
        return false;
    }

    if (
        !runLegacyBattleLoopPhase()
    )
    {
        return false;
    }

    if (stopped())
        return false;

    return returnHomeAfterBattle(
        2
    );
}


bool BattleEngine::runBattle(
    bool rankMode
)
{
    m_rankMode =
        rankMode;

    m_rankForwardClicked =
        false;

    m_rankForwardMissingLogged =
        false;

    if (m_rankMode)
    {
        log(
            "   [RANK] Surrender Time dinonaktifkan. Battle akan dibiarkan sampai selesai."
        );
        log(
            "[RANK] Forward mengikuti timer di Tools > Otomasi."
        );
    }

    if (
        !m_profileManager
        ||
        !m_assetLibrary
        ||
        !m_visionEngine
    )
    {
        return false;
    }

    m_assetLibrary
        ->reload();

    loadBattlePopupConfig();

    const QJsonArray flow =
        attackFlow();

    // Count a battle cycle when it starts, independently of its result.
    if (!stopped() && m_battleStarted) m_battleStarted();
    const bool result = flow.isEmpty()
        ? runLegacyAttack()
        : runDynamicAttack(flow);
    // Includes STOP and all early returns from either battle path.
    m_pendingHeroSkills.clear();
    m_battleRunning = false;
    return result;
}
