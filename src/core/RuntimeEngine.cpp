#include "RuntimeEngine.h"

#include "AssetLibrary.h"
#include "ProfileManager.h"
#include "VisionEngine.h"
#include "OcrEngine.h"
#include "BattleEngine.h"
#include "CustomFlowStore.h"
#include "RecoveryButtonStore.h"
#include "ScrollStep.h"
#include "ZoomStep.h"
#include "CustomPinch.h"
#include "WallFlowStore.h"
#include "AutomationConfig.h"
#include "WorkerReader.h"
#include "UpgradeRunner.h"

#include <QCoreApplication>
#include <QDir>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QProcessEnvironment>
#include <QRegularExpression>
#include <QSet>
#include <QRandomGenerator>
#include <QStandardPaths>
#include <QThread>

#include <algorithm>
#include <cmath>

namespace
{
constexpr const char *CocPackage =
    "com.supercell.clashofclans";

struct RuntimeSnapshot
{
    QString profileName;
    ConfigData config;
    DashboardData dashboard;
    LineupData lineup;
    QJsonArray normalFlow;
    QJsonArray rankFlow;
    QJsonObject wallFlow;
    QString wallFlowError;
    QJsonArray recoveryButtons;
    QJsonObject customFlowRoot;

    QHash<QString, QStringList> roleAssets;
    QHash<QString, QString> assetNames;
};

QJsonArray loadSteps(
    const QString &path
)
{
    QFile file(path);

    if (
        !file.open(
            QIODevice::ReadOnly
        )
    )
    {
        return QJsonArray();
    }

    const QJsonDocument document =
        QJsonDocument::fromJson(
            file.readAll()
        );

    if (!document.isObject())
        return QJsonArray();

    return document
        .object()
        .value("steps")
        .toArray();
}

QJsonArray defaultNormalFlow()
{
    QJsonArray steps;

    auto addRole =
        [&](const QString &role)
    {
        QJsonObject step;
        step["action"] = "CLICK_ROLE";
        step["label"] = "";
        step["role"] = role;
        step["asset_id"] = "";
        step["value"] = 1;
        steps.append(step);
    };

    auto addWait =
        [&](double seconds)
    {
        QJsonObject step;
        step["action"] = "WAIT";
        step["label"] = "";
        step["role"] = "";
        step["asset_id"] = "";
        step["value"] = seconds;
        steps.append(step);
    };

    addRole("attack");
    addWait(1.0);
    addRole("multiplayer");
    addWait(1.0);
    addRole("start_search");
    addWait(4.0);

    return steps;
}

QJsonArray defaultRankFlow()
{
    QJsonArray steps =
        defaultNormalFlow();

    for (
        int index = 0;
        index < steps.size();
        ++index
    )
    {
        if (!steps.at(index).isObject())
            continue;

        QJsonObject step =
            steps.at(index)
                .toObject();

        if (
            step.value("role")
                .toString()
                .trimmed()
                .toLower()
            ==
            "multiplayer"
        )
        {
            step["role"] =
                "rank_multiplayer";

            steps.replace(
                index,
                step
            );
        }
    }

    return steps;
}

QString normalizedMode(
    const QString &mode
)
{
    const QString value =
        mode
            .trimmed()
            .toUpper();

    if (
        value == "RANK"
        ||
        value == "FARM ONLY"
        ||
        value == "UPGRADE + FARM"
    )
    {
        return value;
    }

    return "UPGRADE + FARM";
}

QString normalizedRankNext(
    const QString &mode
)
{
    return mode
        .trimmed()
        .toUpper()
        ==
        "UPGRADE + FARM"
        ? "UPGRADE + FARM"
        : "FARM ONLY";
}


double jsonNumber(
    const QJsonValue &value,
    double fallback
)
{
    if (value.isDouble())
        return value.toDouble(fallback);

    if (value.isString())
    {
        bool ok = false;

        const double parsed =
            value
                .toString()
                .trimmed()
                .toDouble(&ok);

        return ok
            ? parsed
            : fallback;
    }

    return fallback;
}

QString roleLabel(
    const QString &role
)
{
    static const QHash<QString, QString> labels = {
        {"attack", "Attack Button"},
        {"multiplayer", "Multiplayer Button"},
        {"rank_multiplayer", "Rank Multiplayer Button"},
        {"rank_completed", "Completed Button"},
        {"start_search", "Start Search Button"},
        {"confirm_attack", "Confirm Attack Button"},
        {"next", "Next Enemy Button"},
        {"return_home", "Return Home Button"},
        {"try_again", "Try Again Button"},
        {"reload_game", "Reload Game Button"},
        {"close_popup", "Close Popup Button"},
        {"exit_game_cancel", "Exit Game Cancel Button"},
        {"ok_popup", "OK Popup Button"},
        {"builder", "Builder Button"},
        {"wall_item", "Wall Item / Wall Text"},
        {"upgrade_gold", "Upgrade with Gold"},
        {"upgrade_elixir", "Upgrade with Elixir"},
        {"upgrade_confirm", "Upgrade Confirm Button"},
        {"upgrade_note", "Upgrade Note / Warning"},
        {"upgrade_more", "Upgrade More Button"},
        {"add_wall", "Add Wall Button"},
        {"remove_wall", "Remove Wall Button"}
    };

    return labels.value(
        role,
        role
    );
}

struct ParsedAction
{
    QString action;
    QString label;
};

ParsedAction normalizeHomeFlowAction(
    const QString &rawAction,
    const QString &explicitLabel
)
{
    const QString raw =
        rawAction
            .trimmed()
            .toUpper();

    QString label =
        explicitLabel
            .trimmed();

    const QStringList known = {
        "CLICK_ROLE",
        "CLICK_ASSET",
        "WAIT_ROLE",
        "WAIT_ASSET",
        "ADB_BACK",
        "ZOOM_OUT",
        "SCROLL",
        "SWIPE_UP",
        "SWIPE_DOWN",
        "WAIT"
    };

    for (
        const QString &action :
            known
    )
    {
        if (raw == action)
            return {
                action,
                label
            };

        if (
            raw.startsWith(
                action
            )
        )
        {
            QString suffix =
                raw.mid(
                    action.size()
                );

            while (
                !suffix.isEmpty()
                &&
                QString(" +|:-")
                    .contains(
                        suffix.front()
                    )
            )
            {
                suffix.remove(
                    0,
                    1
                );
            }

            while (
                !suffix.isEmpty()
                &&
                QString(" +|:-")
                    .contains(
                        suffix.back()
                    )
            )
            {
                suffix.chop(1);
            }

            if (
                !suffix.isEmpty()
                &&
                label.isEmpty()
            )
            {
                label =
                    suffix;
            }

            return {
                action,
                label
            };
        }
    }

    return {
        raw,
        label
    };
}

class RuntimeWorker final
{
public:
    RuntimeWorker(
        RuntimeEngine *owner,
        VisionEngine *visionEngine,
        OcrEngine *ocrEngine,
        BattleEngine *battleEngine,
        const RuntimeSnapshot &snapshot,
        std::atomic_bool *stopRequested,
        AssetLibrary *assets
    )
        : m_owner(owner),
          m_assets(assets),
          m_visionEngine(visionEngine),
          m_ocrEngine(ocrEngine),
          m_battleEngine(battleEngine),
          m_snapshot(snapshot),
          m_stopRequested(stopRequested),
          m_runtimeMode(
              normalizedMode(
                  snapshot.dashboard.mode
              )
          )
    {
    }

    bool run(
        QString *message
    )
    {
#ifdef MELATI_DEVELOPER_OFFLINE
        log("Melati v1.0.0 - Developer Offline");
#elif defined(MELATI_HARDENED_RELEASE) && defined(MELATI_LICENSE_ENFORCEMENT)
        log(
            "🚀 Melati v1.0.0 - Public Release"
        );
#elif defined(MELATI_HARDENED_RELEASE)
        log(
            "🚀 Melati - Full Farming Runtime v33.3 | Hardened v34.6"
        );
#else
        log(
            "🚀 Melati - Full Farming Runtime v33.3"
        );
#endif
        log(
            QString("   [INSTANCE] PID=%1 | ADB=127.0.0.1:%2")
                .arg(QCoreApplication::applicationPid())
                .arg(m_snapshot.config.port)
        );

        status(
            "RUNNING"
        );

        if (!ensureAdbConnected())
        {
            if (message)
                *message =
                    "ADB tidak terhubung.";

            status(
                "STOPPED"
            );

            return false;
        }

        while (!stopped())
        {
            if (checkAndRecover())
                continue;

            if (
                m_runtimeMode
                ==
                "UPGRADE + FARM"
            )
            {
                runUpgradePlans();

                if (stopped())
                    break;

                if (m_searchRestartBlocked) {
                    log("[WALL CLEANUP] Home belum terverifikasi. Runtime dihentikan sebelum Find Enemy Flow.");
                    if (message) *message = "Home belum terverifikasi setelah Upgrade Wall.";
                    status("STOPPED");
                    return false;
                }
            }

            status(
                "FIND ENEMY"
            );

            const QString completedHomeFlowId =
                m_runtimeMode == "RANK"
                    ? QString("flow_rank")
                    : QString("flow_biasa");

            if (!runFindEnemyFlow())
            {
                if (stopped())
                    break;

                if (message)
                    *message =
                        "Find Enemy Flow gagal.";

                status(
                    "STOPPED"
                );

                return false;
            }

            if (!runAfterFlowTriggers(completedHomeFlowId)) {
                if (stopped()) break;
                if (message) *message = "Custom Flow AFTER FLOW gagal.";
                status("STOPPED");
                return false;
            }

            // Bila Rank Completed ditemukan di Flow Rank, m_runtimeMode sudah
            // berubah ke FARM ONLY / UPGRADE + FARM dan harus lanjut loot scan normal.
            if (
                m_runtimeMode
                ==
                "RANK"
            )
            {
                status(
                    "RANK ATTACK"
                );

                log(
                    "   [RANK] Flow selesai. Loot detection dilewati, langsung menyerang."
                );

                const bool battleOk =
                    m_battleEngine
                    &&
                    m_battleEngine->runBattle(true);

                if (!battleOk)
                {
                    if (stopped())
                        break;

                    log(
                        "⚠️ [BATTLE] Battle/Return Home selesai dengan warning."
                    );
                }
                else if (!runAfterFlowTriggers("battle_flow") || !runAfterFlowTriggers("return_home"))
                {
                    if (stopped()) break;
                    if (message) *message = "Custom Flow setelah Battle / Return Home gagal.";
                    status("STOPPED");
                    return false;
                }

                if (battleOk && !stopped()) recordCompletedBattle();
                if (!sleepRandomRest())
                    break;

                continue;
            }

            const SearchResult search =
                runEnemySearchLoop();

            if (
                search
                ==
                SearchResult::Stopped
            )
            {
                break;
            }

            if (
                search
                ==
                SearchResult::Error
            )
            {
                // Auto restart normally begins from Home; do not let it run from an unknown search screen.
                m_searchRestartBlocked = !detectRole("attack").found;
                if (message)
                    *message =
                        "Enemy search gagal.";

                status(
                    "STOPPED"
                );

                return false;
            }

            if (
                search
                ==
                SearchResult::RestartHome
            )
            {
                if (!waitForRole("attack", 8.0).found) {
                    if (stopped()) break;
                    m_searchRestartBlocked = true;
                    log("[SEARCH] Home belum terverifikasi setelah recovery. Hentikan runtime dengan aman.");
                    if (message) *message = "Home belum terverifikasi setelah recovery pencarian.";
                    status("STOPPED");
                    return false;
                }
                continue;
            }

            status(
                "ATTACK"
            );

            log(
                "   [$$$] MULAI PENYERANGAN"
            );

            const bool battleOk =
                m_battleEngine
                &&
                m_battleEngine->runBattle();

            if (!battleOk)
            {
                if (stopped())
                    break;

                log(
                    "⚠️ [BATTLE] Battle/Return Home selesai dengan warning."
                );
            }
            else if (!runAfterFlowTriggers("battle_flow") || !runAfterFlowTriggers("return_home"))
            {
                if (stopped()) break;
                if (message) *message = "Custom Flow setelah Battle / Return Home gagal.";
                status("STOPPED");
                return false;
            }

            if (battleOk && !stopped()) recordCompletedBattle();
            if (!sleepRandomRest())
                break;
        }

        if (message)
        {
            *message =
                stopped()
                ? "Dihentikan user."
                : "Runtime selesai.";
        }

        status(
            "STOPPED"
        );

        log(
            "🛑 Bot Berhenti."
        );

        return !stopped();
    }

    bool runCustomFlowOnly(const QString &flowId, QString *message)
    {
        log("🚀 Melati - Custom Flow Runtime v26");
        log(QString("   [INSTANCE] PID=%1 | ADB=127.0.0.1:%2")
                .arg(QCoreApplication::applicationPid())
                .arg(m_snapshot.config.port));
        status("CUSTOM FLOW");

        if (!ensureAdbConnected()) {
            if (message) *message = "ADB tidak terhubung.";
            status("STOPPED");
            return false;
        }

        const bool ok = runCustomFlowById(flowId);
        if (message) {
            *message = stopped()
                ? "Custom Flow dihentikan user."
                : (ok ? "Custom Flow selesai." : "Custom Flow gagal.");
        }
        status("STOPPED");
        log(ok ? "✅ [CUSTOM FLOW] Selesai." : "🛑 [CUSTOM FLOW] Gagal / dihentikan.");
        return ok && !stopped();
    }

    // v27: hard runtime failure is not treated the same as a user STOP.
    // If ADB is still reachable, restart the same runtime snapshot after 5 seconds.
    bool runWithAutoRestart(QString *message)
    {
        m_consecutiveAutoRestarts = 0;
        while (!stopped())
        {
            QString attemptMessage;
            m_runtimeMode = normalizedMode(m_snapshot.dashboard.mode);
            m_customCallStack.clear();

            m_searchRestartBlocked = false;
            const bool ok = run(&attemptMessage);
            if (stopped())
            {
                if (message) *message = "Dihentikan user.";
                return false;
            }
            if (ok)
            {
                if (message) *message = attemptMessage;
                return true;
            }

            if (m_searchRestartBlocked) {
                log("[AUTO RESTART] Home belum terverifikasi; restart sesi dibatalkan.");
                if (message) *message = attemptMessage;
                status("STOPPED");
                return false;
            }

            if (!AutomationConfig::restartAllowed(m_consecutiveAutoRestarts, static_cast<int>(policy("max_restarts")))) {
                log("[AUTO RESTART] Batas restart berturut-turut tercapai. Bot dihentikan.");
                if(message)*message="Batas restart berturut-turut tercapai.";
                status("STOPPED");return false;
            }
            ++m_consecutiveAutoRestarts;
            status("ADB CHECK");
            log(QString("⚠️ [AUTO RESTART] Runtime berhenti karena kondisi internal: %1")
                    .arg(attemptMessage.isEmpty() ? QString("unknown error") : attemptMessage));
            log("   [AUTO RESTART] Cek koneksi ADB sebelum benar-benar berhenti...");

            if (!adbOnlineForAutoRestart())
            {
                log("🛑 [AUTO RESTART] ADB tidak tersambung / bukan status device. Auto restart dibatalkan.");
                if (message) *message = attemptMessage + " | ADB tidak tersambung.";
                return false;
            }

            const double restartDelay=policy("restart_delay");
            status("RESTART WAIT");
            log(QString("[AUTO RESTART] %1/%2 · tunggu %3 s").arg(m_consecutiveAutoRestarts).arg(policy("max_restarts")).arg(restartDelay));
            if(!sleepInterruptible(restartDelay))return false;
        }

        if (message) *message = "Dihentikan user.";
        return false;
    }

    bool runCustomFlowOnlyWithAutoRestart(const QString &flowId, QString *message)
    {
        int restartNo = 0;
        while (!stopped())
        {
            QString attemptMessage;
            m_customCallStack.clear();
            const bool ok = runCustomFlowOnly(flowId, &attemptMessage);
            if (stopped())
            {
                if (message) *message = "Custom Flow dihentikan user.";
                return false;
            }
            if (ok)
            {
                if (message) *message = attemptMessage;
                return true;
            }

            if (!AutomationConfig::restartAllowed(restartNo, static_cast<int>(policy("max_restarts")))) {
                log("[AUTO RESTART] Batas restart sesi tercapai. Bot dihentikan.");
                if(message)*message="Batas restart sesi tercapai.";
                status("STOPPED");return false;
            }
            ++restartNo;
            status("ADB CHECK");
            log(QString("⚠️ [AUTO RESTART] Custom Flow berhenti karena error: %1")
                    .arg(attemptMessage.isEmpty() ? QString("unknown error") : attemptMessage));
            log("   [AUTO RESTART] Cek koneksi ADB sebelum berhenti...");
            if (!adbOnlineForAutoRestart())
            {
                log("🛑 [AUTO RESTART] ADB tidak tersambung / bukan status device. Custom Flow tidak direstart.");
                if (message) *message = attemptMessage + " | ADB tidak tersambung.";
                return false;
            }

            const double restartDelay=policy("restart_delay");
            status("RESTART WAIT");
            log(QString("[AUTO RESTART] %1/%2 · tunggu %3 s").arg(restartNo).arg(policy("max_restarts")).arg(restartDelay));
            if(!sleepInterruptible(restartDelay))return false;
        }

        if (message) *message = "Custom Flow dihentikan user.";
        return false;
    }

private:
    enum class SearchResult
    {
        TargetFound,
        RestartHome,
        Stopped,
        Error
    };

    AssetLibrary *m_assets = nullptr;
    RuntimeEngine *m_owner =
        nullptr;

    VisionEngine *m_visionEngine =
        nullptr;

    OcrEngine *m_ocrEngine =
        nullptr;

    BattleEngine *m_battleEngine =
        nullptr;

    RuntimeSnapshot m_snapshot;

    std::atomic_bool *m_stopRequested =
        nullptr;

    QString m_runtimeMode;
    QSet<QString> m_customCallStack;
    bool m_searchRestartBlocked = false;
    qint64 m_completedBattles = 0;
    int m_consecutiveAutoRestarts = 0;

    void recordCompletedBattle()
    {
        ++m_completedBattles;
        // Reset only after a completed battle/return-home cycle and successful
        // after-flow triggers. Merely relaunching CoC is not a healthy cycle.
        if (m_consecutiveAutoRestarts > 0) {
            m_consecutiveAutoRestarts = 0;
            log("[AUTO RESTART] Siklus battle berhasil. Counter restart direset ke 0.");
        }
    }
    qint64 m_lastWallCheckBattle = 0;
    bool m_hasCheckedWallResources = false;

    bool stopped() const
    {
        return m_stopRequested
            &&
            m_stopRequested
                ->load();
    }

    void log(
        const QString &message
    ) const
    {
        if (m_owner)
            emit m_owner
                ->logMessage(
                    message
                );
    }

    void status(
        const QString &message
    ) const
    {
        if (m_owner)
            emit m_owner
                ->statusChanged(
                    message
                );
    }

    void noteWallsUpgraded(int wallCount) const
    {
        // A payment click has already been sent. A Stop after that click must
        // not make the metric disappear while its queued UI signal is pending.
        if (m_owner && wallCount>0) {
            log(QString("[WALL COUNTER] Pembayaran dikirim: +%1 Wall (profil: %2).")
                .arg(wallCount).arg(m_snapshot.profileName));
            emit m_owner->wallsUpgraded(m_snapshot.profileName, wallCount);
        }
    }

    void noteRecoveryAction() const
    {
        if (m_owner && !stopped()) emit m_owner->recoveryAction();
    }

    bool sleepInterruptible(
        double seconds
    ) const
    {
        seconds =
            std::max(
                0.0,
                seconds
            );

        const qint64 totalMs =
            static_cast<qint64>(
                std::llround(
                    seconds
                    *
                    1000.0
                )
            );

        qint64 elapsed = 0;

        while (
            elapsed < totalMs
        )
        {
            if (stopped())
                return false;

            const qint64 chunk =
                std::min<qint64>(
                    50,
                    totalMs - elapsed
                );

            QThread::msleep(
                static_cast<unsigned long>(
                    chunk
                )
            );

            elapsed +=
                chunk;
        }

        return !stopped();
    }

    struct UpgradeMorePair
    {
        UpgradeMoreButtonState gold, elixir, add;
        bool valid() const {
            // A reliable ACTIVE currency can be paid even when the OTHER
            // currency was NOT_FOUND or its digits were UNKNOWN/RED.
            // A missing role NEVER authorizes clicking that missing button.
            // If both exist, their candidate rectangles must not overlap.
            const bool goldVerified=gold.readable() && !gold.buttonRect.isEmpty();
            const bool elixirVerified=elixir.readable() && !elixir.buttonRect.isEmpty();
            if (!goldVerified && !elixirVerified) return false;
            if (gold.found && elixir.found &&
                gold.buttonRect.intersects(elixir.buttonRect)) return false;
            return true;
        }
    };

    QImage captureScreen() const
    {
        if (!m_visionEngine)
            return QImage();

        QString error;
        const QImage screen =
            m_visionEngine
                ->captureScreenshot(
                    &error
                );

        if (
            screen.isNull()
            &&
            !error.isEmpty()
        )
        {
            log(
                QString(
                    "⚠️ [ADB] Screenshot gagal: %1"
                )
                .arg(error)
            );
        }

        return screen;
    }

    UpgradeMorePair readUpgradeMoreStates(int retries, double delay, bool includeAdd=true) const
    {
        UpgradeMorePair last;
        QString goldDiagnostic, elixirDiagnostic;
        if (!m_visionEngine) return last;
        for (int attempt=0;attempt<std::max(1,retries);++attempt) {
            if (stopped()) return {};
            const auto screen=captureScreen();
            if (screen.isNull()) return {};
            const auto &config=m_snapshot.config.automation;
            // Detect independently. The previous GOLD-first sequence suppressed
            // ELIXIR if a wrong GOLD candidate overlapped its button.
            const auto goldArea=AutomationConfig::upgradeMoreCostRect(config,"upgrade_gold");
            const auto elixirArea=AutomationConfig::upgradeMoreCostRect(config,"upgrade_elixir");
            last.gold=m_visionEngine->detectUpgradeMoreResourceState(
                "upgrade_gold",screen,nullptr,goldArea,config,&goldDiagnostic);
            last.elixir=m_visionEngine->detectUpgradeMoreResourceState(
                "upgrade_elixir",screen,nullptr,elixirArea,config,&elixirDiagnostic);
            if (last.gold.found && last.elixir.found &&
                last.gold.buttonRect.intersects(last.elixir.buttonRect)) {
                // Prefer the stronger resource-icon evidence, then search for
                // the other button outside the winner. No guessed click when
                // the two roles still resolve to the same on-screen control.
                if (last.elixir.iconRatio >= last.gold.iconRatio)
                    last.gold=m_visionEngine->detectUpgradeMoreResourceState(
                        "upgrade_gold",screen,&last.elixir,goldArea,config,&goldDiagnostic);
                else
                    last.elixir=m_visionEngine->detectUpgradeMoreResourceState(
                        "upgrade_elixir",screen,&last.gold,elixirArea,config,&elixirDiagnostic);
            }
            if (includeAdd) last.add=m_visionEngine->detectUpgradeMoreAddWallState(screen);
            if (last.valid() && (!includeAdd || last.add.readable())) {
                if (goldDiagnostic.startsWith("ASSET_FALLBACK"))
                    log("[WALL VISION] " + goldDiagnostic);
                if (elixirDiagnostic.startsWith("ASSET_FALLBACK"))
                    log("[WALL VISION] " + elixirDiagnostic);
                return last;
            }
            if (attempt<retries-1 && !sleepInterruptible(delay)) return {};
        }
        if (!last.valid()) {
            log("[WALL VISION] " + goldDiagnostic);
            log("[WALL VISION] " + elixirDiagnostic);
        }
        return last;
    }

    bool validateWallRoles(
        const QStringList &required,
        const QString &prefix
    ) const
    {
        QStringList missing;

        for (const QString &role : required)
        {
            if (!hasRole(role))
            {
                missing << roleLabel(role);
            }
        }

        if (!missing.isEmpty())
        {
            log(
                QString(
                    "❌ %1 Asset role belum lengkap: %2"
                )
                .arg(prefix)
                .arg(
                    missing.join(
                        ", "
                    )
                )
            );

            log(
                "   Tambahkan/crop asset tersebut di Tools > System Visual Roles."
            );

            return false;
        }

        return true;
    }

    void runWallUpgradeMore()
    {
        status("UPGRADE WALL");
        log("[UPGRADE MORE] Mulai persiapan Wall.");
        if (!validateWallRoles({"builder","wall_item","upgrade_more","add_wall",
                "remove_wall","upgrade_gold","upgrade_elixir"},"[UPGRADE MORE]")) return;

        const int maxAdd=int(policy("wall_add"));
        const int maxRemove=int(policy("wall_remove"));
        const double wait=policy("wall_wait");
        const bool preferElixir=m_snapshot.config.automation.value("wall_resource").toString()=="ELIXIR";
        // Only one successful purchase per currency in one Home check. Previously
        // wall_cycles could repeat the same spent resource until the cap.
        bool usedGold=false,usedElixir=false;
        const int maxCycles=std::min(2,int(policy("wall_cycles")));
        auto describe=[](const UpgradeMoreButtonState &s) {
            if (!s.found) return QString("NOT_FOUND");
            return QString("%1 @(%2,%3) merah=%4% putih=%5%")
                .arg(s.state).arg(s.center.x()).arg(s.center.y())
                .arg(s.redRatio*100,0,'f',1).arg(s.whiteRatio*100,0,'f',1);
        };
        auto report=[&](const QString &phase,const UpgradeMorePair &states) {
            log(QString("[UPGRADE MORE] %1 | GOLD %2 | ELIXIR %3 | ADD %4")
                .arg(phase,describe(states.gold),describe(states.elixir),
                    states.add.found?states.add.state:QString("—")));
        };
        auto fail=[&](const QString &reason) {
            log("[UPGRADE MORE] "+reason+" Upgrade dihentikan.");
            // Keep one failure screenshot so an actual misconfigured asset can
            // be diagnosed without guessing from OCR coordinates. Never use
            // an uncertain match as a payment click target.
            if (reason.contains("tidak lengkap") ||
                reason.contains("tidak terbaca") ||
                reason.contains("validasi harga",Qt::CaseInsensitive) ||
                reason.contains("Add Wall") || reason.contains("UNKNOWN")) {
                const QImage debugFrame=captureScreen();
                if (!debugFrame.isNull()) {
                    const QString dirPath=QDir::tempPath()+QString("/Melati/WallPriceDiagnostics/%1").arg(m_snapshot.config.port);
                    QDir().mkpath(dirPath);
                    const QString filePath=dirPath+"/wall_price_"+
                        QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss_zzz")+".png";
                    if (debugFrame.save(filePath)) {
                        log("[UPGRADE MORE] Screenshot diagnostik: "+filePath);
                        // A bounded log directory avoids unbounded growth
                        // when the automation retries many Home checks.
                        QDir dir(dirPath);
                        const QStringList files=dir.entryList(
                            {"wall_price_*.png"},QDir::Files,QDir::Time);
                        for (int i=10;i<files.size();++i) dir.remove(files.at(i));
                    }
                }
            }
            // All Wall exits share the visual cleanup in runWallUpgrade().
        };
        auto chosen=[&](const UpgradeMorePair &s)->QString {
            if (!s.valid()) return {};
            return AutomationConfig::chooseUnusedResource(
                s.gold.state=="ACTIVE",s.elixir.state=="ACTIVE",
                usedGold,usedElixir,preferElixir);
        };

        for (int cycle=0;cycle<maxCycles && !stopped();++cycle) {
            if (usedGold && usedElixir) break;
            // Never start the second currency from a leftover Wall dialog.
            if (cycle > 0 && !restoreHomeAfterWall()) {
                if (!stopped()) m_searchRestartBlocked = true;
                return;
            }
            if (checkAndRecover() || !prepareWall()) return;
            if (!sleepInterruptible(wait)) return;
            if (!clickRole("upgrade_more",true,3,.35)) {
                fail("Tombol Upgrade More tidak ditemukan.");return;
            }
            int selected=AutomationConfig::wallSelectionAfterAction(0,"UPGRADE_MORE");
            if (!sleepInterruptible(wait)) return;
            auto states=readUpgradeMoreStates(3,wait);
            report("Awal",states);
            if (states.valid() && (!states.gold.found || !states.elixir.found)) {
                log("[UPGRADE MORE] Salah satu tombol tidak ditemukan. "
                    "Hanya resource ACTIVE yang terverifikasi yang boleh digunakan.");
            }
            if (!states.valid()) {
                fail("Tidak ada tombol resource ACTIVE terverifikasi, "
                     "atau kandidat Gold/Elixir saling tumpang tindih.");
                return;
            }
            const bool goldAvailableAtBase=states.gold.state=="ACTIVE" && !usedGold;
            const bool elixirAvailableAtBase=states.elixir.state=="ACTIVE" && !usedElixir;
            const bool otherInitiallyAvailable=goldAvailableAtBase || elixirAvailableAtBase;
            if (!otherInitiallyAvailable) {
                log("[UPGRADE MORE] Tidak ada resource tersisa yang aktif untuk 1 Wall. Lanjut attack.");
                return;
            }

            // Reducing the selection updates the running count: one base Wall,
            // +1 for each ADD, -1 for each successful REMOVE.
            auto removeUntilAffordable=[&]() -> bool {
                for (int removed=1;removed<=maxRemove && selected>1 && !stopped();++removed) {
                    if (!clickRole("remove_wall",true,3,.25)) return false;
                    selected=AutomationConfig::wallSelectionAfterAction(selected,"REMOVE_WALL");
                    if (!sleepInterruptible(wait)) return false;
                    states=readUpgradeMoreStates(3,wait,false);
                    report(QString("Remove %1/%2 · selected=%3").arg(removed).arg(maxRemove).arg(selected),states);
                    if (!states.valid()) return false;
                    if (!chosen(states).isEmpty()) return true;
                }
                return false;
            };

            int added=0;
            bool partialPriceReported=false;
            while (!stopped()) {
                if (!states.valid()) {fail("Kedua harga UNKNOWN atau posisi tombol tidak valid.");return;}
                if (!partialPriceReported && (!states.gold.readable() || !states.elixir.readable())) {
                    log("[UPGRADE MORE] Satu harga UNKNOWN. Hanya tombol dengan status ACTIVE "
                        "yang boleh dipakai; harga UNKNOWN tidak memblokir resource lain.");
                    partialPriceReported=true;
                }
                if (chosen(states).isEmpty()) {
                    if (selected<=1 || !removeUntilAffordable()) {
                        log("[UPGRADE MORE] Gold/Elixir tidak cukup untuk pilihan ini. Lanjut attack.");
                        return;
                    }
                    break;
                }
                if (!states.add.readable()) {
                    // The selected Wall(s) can still be upgraded safely when
                    // an independently identified price is ACTIVE. We simply
                    // decline further Add clicks and revalidate before paying.
                    log("[UPGRADE MORE] Add Wall tidak terbaca. "
                        "Tidak menambah Wall; validasi harga ulang lalu bayar pilihan saat ini.");
                    break;
                }
                if (states.add.state=="RED") {
                    log(QString("[UPGRADE MORE] Add Wall MERAH: batas tambahan tercapai. "
                        "Bayar %1 Wall via %2, tanpa Add lagi.")
                        .arg(selected).arg(chosen(states)));
                    break;
                }
                if (added>=maxAdd) break;
                // All three controls came from the same frame.
                if (stopped() || !adbClick(states.add.center.x(),states.add.center.y())) return;
                selected=AutomationConfig::wallSelectionAfterAction(selected,"ADD_WALL");
                ++added;
                if (!sleepInterruptible(wait)) return;
                states=readUpgradeMoreStates(3,wait);
                report(QString("Add %1/%2 · selected=%3").arg(added).arg(maxAdd).arg(selected),states);
            }
            if (stopped()) return;

            // Do not spend using a button/price from before the last Add/Remove.
            states=readUpgradeMoreStates(3,wait,false);
            if (!states.valid()) {fail("Harga tidak terbaca sebelum klik upgrade.");return;}
            if (chosen(states).isEmpty()) {
                if (!removeUntilAffordable()) {
                    log("[UPGRADE MORE] Tidak ada harga yang terjangkau setelah Remove. Lanjut attack.");
                    return;
                }
                states=readUpgradeMoreStates(3,wait,false);
                if (!states.valid()) {fail("Validasi harga terakhir gagal.");return;}
            }
            const QString currency=chosen(states);
            if (currency.isEmpty()) {
                log("[UPGRADE MORE] Tidak ada resource belum terpakai yang aktif. Lanjut attack.");
                return;
            }
            const auto &target=currency=="GOLD" ? states.gold : states.elixir;
            if (!target.readable() || target.state!="ACTIVE") {
                fail("Tidak ada harga putih yang terbaca.");return;
            }
            log(QString("[UPGRADE MORE] Klik %1 @(%2,%3), pilihan=%4 Wall.")
                .arg(currency).arg(target.center.x()).arg(target.center.y()).arg(selected));
            if (stopped() || !adbClick(target.center.x(),target.center.y())) return;
            // Record the selected Wall count immediately after the successful
            // ADB payment click. Previously Stop during the following wait
            // silently skipped the counter even though payment was already sent.
            noteWallsUpgraded(selected);
            if (!sleepInterruptible(wait)) return;
            if (hasRole("ok_popup") && clickRole("ok_popup",false,3,.35)) {
                log("[UPGRADE MORE] OK Popup diklik.");
                if (!sleepInterruptible(wait)) return;
            }
            // Counter already recorded on successful payment click above;
            // the optional popup/settle delay cannot count it twice.
            if (currency=="GOLD") usedGold=true; else usedElixir=true;
            log(QString("[UPGRADE MORE] %1 Wall dikirim via %2. GOLD=%3 ELIXIR=%4")
                .arg(selected).arg(currency).arg(usedGold?"USED":"AVAILABLE")
                .arg(usedElixir?"USED":"AVAILABLE"));
            if (usedGold && usedElixir) {
                log("[UPGRADE MORE] Gold dan Elixir sudah dipakai sekali. Selesai, lanjut attack.");
                return;
            }
            // If the other currency was already red at the base 1-Wall cost,
            // reopening Builder is pointless; go farm instead.
            if ((!usedGold && !goldAvailableAtBase) || (!usedElixir && !elixirAvailableAtBase)) {
                log("[UPGRADE MORE] Resource kedua tidak aktif sejak awal. Lanjut attack.");
                return;
            }
            log("[UPGRADE MORE] Satu resource telah dipakai. Periksa resource lainnya maksimal sekali.");
        }
        log("[UPGRADE MORE] Siklus resource selesai. Lanjut attack.");
    }

    bool restoreHomeAfterWall()
    {
        // A Wall payment may already have returned us to the village. Android
        // Back at that point opens Exit game. Never send Back from this cleanup.
        // Every click needs a fresh visual match; never use OK/Confirm here.
        constexpr int maxAttempts = 5;
        constexpr int maxCloseClicks = 2;
        int closeClicks = 0;
        const double settle = std::clamp(policy("wall_wait"), 0.35, 2.0);
        for (int attempt = 0; attempt < maxAttempts && !stopped(); ++attempt) {
            const QImage screen = captureScreen();
            if (!screen.isNull()) {
                // A dedicated Cancel asset takes precedence over Home, which can
                // still be visible behind a modal. Never click generic OK.
                const auto cancel = detectRoleOnImage("exit_game_cancel", screen);
                const auto close = detectRoleOnImage("close_popup", screen);
                if (cancel.found || close.found) {
                    if (closeClicks >= maxCloseClicks) break;
                    const auto &button = cancel.found ? cancel : close;
                    const QString role = cancel.found ? "exit_game_cancel" : "close_popup";
                    if (stopped() || !adbClick(button.x, button.y)) break;
                    ++closeClicks;
                    log(QString("[WALL CLEANUP] %1 diklik berdasarkan gambar; cek Home ulang.").arg(roleLabel(role)));
                } else if (detectRoleOnImage("attack", screen).found) {
                    log("[WALL CLEANUP] Home terverifikasi. Tidak mengirim Back.");
                    return !stopped();
                }
            }
            if (attempt + 1 < maxAttempts && !sleepInterruptible(settle)) return false;
        }
        if (!stopped())
            log("[WALL CLEANUP] Home belum terverifikasi. Tidak mengirim Back atau Zoom Out. Periksa layar dan asset Close Popup / Exit Game Cancel.");
        return false;
    }

    void runWallUpgrade()
    {
        // Single Wall has been retired. All success/early-failure exits reach
        // the same visual cleanup; STOP must not send any more input.
        runWallUpgradeMore();
        if (!stopped() && !m_searchRestartBlocked && !restoreHomeAfterWall())
            if (!stopped()) m_searchRestartBlocked = true;
    }

    bool checkHomeResources()
    {
        if (!m_ocrEngine)
        {
            log(
                "⚠️ [OCR] Home OCR engine belum tersedia."
            );

            return false;
        }

        if (!detectRole("attack").found) {
            log("[OCR] Home belum terverifikasi; lewati pengecekan resource dan upgrade Wall.");
            return false;
        }

        status(
            "CHECK HOME"
        );

        const HomeResourceResult home =
            m_ocrEngine
                ->readHomeResources();

        if (!home.error.isEmpty())
        {
            log(
                QString(
                    "⚠️ [OCR] Gagal baca resource Home: %1"
                )
                .arg(home.error)
            );

            return false;
        }

        log("[OCR SINGLE] " + home.diagnostic);
        log(
            QString(
                "   🏠 Home: G=%1 | E=%2"
            )
            .arg(home.gold)
            .arg(home.elixir)
        );

        const qint64 limitGold =
            m_snapshot
                .config
                .minUpgradeGold;

        const qint64 limitElixir =
            m_snapshot
                .config
                .minUpgradeElixir;

        const bool triggerGold =
            limitGold > 0
            &&
            home.gold >= limitGold;

        const bool triggerElixir =
            limitElixir > 0
            &&
            home.elixir >= limitElixir;

        if (triggerGold)
        {
            log(
                QString(
                    "   ✅ Trigger Gold: %1 >= %2"
                )
                .arg(home.gold)
                .arg(limitGold)
            );
        }
        else if (
            limitGold > 0
            &&
            home.gold < limitGold
        )
        {
            log(
                QString(
                    "   ℹ️ Skip Gold: Kurang %1"
                )
                .arg(
                    limitGold
                    -
                    home.gold
                )
            );
        }

        if (triggerElixir)
        {
            log(
                QString(
                    "   ✅ Trigger Elixir: %1 >= %2"
                )
                .arg(home.elixir)
                .arg(limitElixir)
            );
        }
        else if (
            limitElixir > 0
            &&
            home.elixir < limitElixir
        )
        {
            log(
                QString(
                    "   ℹ️ Skip Elixir: Kurang %1"
                )
                .arg(
                    limitElixir
                    -
                    home.elixir
                )
            );
        }

        if (
            triggerGold
            ||
            triggerElixir
        )
        {
            log(
"   🧱 [UPGRADE] Threshold terpenuhi. Jalankan UPGRADE MORE."
            );

            runWallUpgrade();

            if (stopped())
                return true;

            if (m_searchRestartBlocked) return false;
        }

        return true;
    }

    SearchResult runEnemySearchLoop()
    {
        int consecutiveStuck = 0;
        qint64 previousGold = -1;
        qint64 previousElixir = -1;

        while (!stopped())
        {
            if (
                !m_snapshot
                    .roleAssets
                    .value("reload_search")
                    .isEmpty()
            )
            {
                const VisionMatch reload =
                    detectRole(
                        "reload_search"
                    );

                if (reload.found)
                {
                    log(
                        "⚠️ Disconnect / reload search marker terdeteksi."
                    );

                    return SearchResult::RestartHome;
                }
            }

            if (checkAndRecover())
                return SearchResult::RestartHome;

            if (!m_ocrEngine)
            {
                log(
                    "❌ [OCR] Enemy loot OCR engine belum tersedia."
                );

                return SearchResult::Error;
            }

            status(
                "SCAN ENEMY"
            );

            const EnemyLootResult loot =
                m_ocrEngine
                    ->readEnemyLoot();

            if (stopped()) return SearchResult::Stopped;
            if (!loot.error.isEmpty())
            {
                log(QString("⚠️ [OCR] Enemy loot gagal dibaca: %1").arg(loot.error));
                // A failed scan is an unknown enemy, not zero loot and not a navigation failure.
                previousGold = previousElixir = -1;
                consecutiveStuck = 0;
                log("[SEARCH] Skip enemy: OCR invalid. Cari Next via gambar...");
            }
            else
            {
                log("[OCR SINGLE] " + loot.diagnostic);

                log(
                    QString(
                        "   👀 Musuh: G=%1 | E=%2"
                    )
                    .arg(loot.gold)
                    .arg(loot.elixir)
                );

                if (
                    loot.gold == previousGold
                    &&
                    loot.elixir == previousElixir
                )
                {
                    ++consecutiveStuck;
                }
                else
                {
                    consecutiveStuck = 0;
                }

                previousGold =
                    loot.gold;

                previousElixir =
                    loot.elixir;

                if (consecutiveStuck >= 2)
                {
                    log(
                        "\n   ⚠️ TERDETEKSI STUCK (angka loot sama 2x berturut-turut)!"
                    );

                    if (
                        recoverCocForegroundIfNeeded()
                    )
                    {
                        return SearchResult::RestartHome;
                    }

                    if (!checkAndRecover()) {
                        log("[RECOVERY] Tidak ada indikator recovery aktif. Kembali dari pencarian.");
                        if (!adbBack()) return SearchResult::Error;
                    }

                    return SearchResult::RestartHome;
                }

                // If Next has not changed the displayed loot yet, wait before sending another tap.
                if (consecutiveStuck > 0) {
                    if (!sleepInterruptible(0.5)) return SearchResult::Stopped;
                    continue;
                }
                if (stopped()) return SearchResult::Stopped;
                const qint64 minGold =
                    m_snapshot
                        .config
                        .minLootGold;

                const qint64 minElixir =
                    m_snapshot
                        .config
                        .minLootElixir;

                if (
                    loot.gold >= minGold
                    ||
                    loot.elixir >= minElixir
                )
                {
                    log(
                        "   [$$$] TARGET LOOT COCOK. Battle Engine akan mengambil alih pada fase berikutnya."
                    );

                    return SearchResult::TargetFound;
                }

                log(
                    "   [SKIP] Resource Rendah. Cari Next via gambar..."
                );

            }

            status(
                "NEXT ENEMY"
            );

            if (!clickRole("next", true, 5, 0.5))
            {
                if (stopped()) return SearchResult::Stopped;
                // Only actual navigation failure can enter recovery, not an OCR error.
                log("[SEARCH] Next gagal; validasi kondisi layar.");
                if (detectRole("attack").found) return SearchResult::RestartHome;
                if (checkAndRecover()) {
                    if (stopped()) return SearchResult::Stopped;
                    if (detectRole("attack").found) return SearchResult::RestartHome;
                    if (!clickRole("next", true, 5, 0.5)) {
                        if (stopped()) return SearchResult::Stopped;
                        if (detectRole("attack").found) return SearchResult::RestartHome;
                        log("[SEARCH] Next tetap gagal setelah recovery. Hentikan pencarian dengan aman.");
                        return SearchResult::Error;
                    }
                } else {
                    log("[SEARCH] Next dan Home tidak terverifikasi; tidak mengirim BACK secara buta.");
                    return SearchResult::Error;
                }
            }

            if (
                !sleepInterruptible(
                    policy("next_wait")
                )
            )
            {
                return SearchResult::Stopped;
            }
        }

        return SearchResult::Stopped;
    }

    bool sleepRandomRest()
    {
        const double low=policy("rest_min"),high=std::max(low,policy("rest_max"));
        const double seconds=low+(high-low)*QRandomGenerator::global()->generateDouble();
        log(QString("[REST] %1 s").arg(seconds,0,'f',1));
        return sleepInterruptible(seconds);
    }

    QString adbPath() const
    {
        return m_snapshot
            .config
            .adbPath
            .trimmed()
            .remove('"');
    }

    QString adbDevice() const
    {
        return QString(
            "127.0.0.1:%1"
        )
        .arg(
            m_snapshot
                .config
                .port
        );
    }

    bool process(
        const QString &program,
        const QStringList &arguments,
        int timeoutMs,
        QByteArray *stdoutData = nullptr,
        QByteArray *stderrData = nullptr,
        int *exitCode = nullptr
    ) const
    {
        QProcess proc;

        proc.setProgram(
            program
        );

        proc.setArguments(
            arguments
        );

        proc.start();

        if (
            !proc.waitForStarted(
                std::min(
                    timeoutMs,
                    10000
                )
            )
        )
        {
            return false;
        }

        if (
            !proc.waitForFinished(
                timeoutMs
            )
        )
        {
            proc.kill();
            proc.waitForFinished(
                3000
            );

            return false;
        }

        if (stdoutData)
            *stdoutData =
                proc.readAllStandardOutput();

        if (stderrData)
            *stderrData =
                proc.readAllStandardError();

        if (exitCode)
            *exitCode =
                proc.exitCode();

        return proc.exitStatus()
            ==
            QProcess::NormalExit;
    }

    bool adbOnlineForAutoRestart() const
    {
        const QString adb = adbPath();
        if (adb.isEmpty() || !QFileInfo(adb).isFile())
            return false;

        QByteArray output;
        if (!process(adb, {"devices"}, 10000, &output))
            return false;

        const QString device = QRegularExpression::escape(adbDevice());
        const QRegularExpression onlineLine(
            QString("(?:^|\n)%1\\s+device(?:\\s|$)").arg(device));
        return onlineLine.match(QString::fromLocal8Bit(output)).hasMatch();
    }

    bool ensureAdbConnected() const
    {
        const QString adb =
            adbPath();

        if (
            adb.isEmpty()
            ||
            !QFileInfo(adb)
                .isFile()
        )
        {
            log(
                QString(
                    "❌ [ADB] adb.exe tidak ditemukan: %1"
                )
                .arg(adb)
            );

            return false;
        }

        process(
            adb,
            {
                "connect",
                adbDevice()
            },
            10000
        );

        QByteArray output;

        if (
            !process(
                adb,
                {"devices"},
                10000,
                &output
            )
        )
        {
            log(
                "❌ [ADB] Gagal menjalankan adb devices."
            );

            return false;
        }

        const QString devices =
            QString::fromLocal8Bit(
                output
            );

        const bool connected =
            devices.contains(
                adbDevice()
            );

        log(
            connected
                ? QString(
                    "✅ [ADB] Connected %1"
                )
                .arg(
                    adbDevice()
                )
                : QString(
                    "❌ [ADB] Device %1 tidak terlihat."
                )
                .arg(
                    adbDevice()
                )
        );

        return connected;
    }

    bool adbCommand(
        const QStringList &command,
        int timeoutMs = 10000
    ) const
    {
        QStringList arguments = {
            "-s",
            adbDevice()
        };

        arguments.append(
            command
        );

        int exitCode = -1;

        if (
            !process(
                adbPath(),
                arguments,
                timeoutMs,
                nullptr,
                nullptr,
                &exitCode
            )
        )
        {
            return false;
        }

        return exitCode == 0;
    }

    QString adbOutput(
        const QStringList &command,
        int timeoutMs = 6000
    ) const
    {
        QStringList arguments = {
            "-s",
            adbDevice()
        };

        arguments.append(
            command
        );

        QByteArray output;

        if (
            !process(
                adbPath(),
                arguments,
                timeoutMs,
                &output
            )
        )
        {
            return QString();
        }

        return QString::fromLocal8Bit(
            output
        );
    }

    bool adbClick(
        int x,
        int y
    ) const
    {
        return adbCommand(
            {
                "shell",
                "input",
                "tap",
                QString::number(x),
                QString::number(y)
            }
        );
    }

    bool adbBack() const
    {
        return adbCommand(
            {
                "shell",
                "input",
                "keyevent",
                "4"
            }
        );
    }

    bool adbScrollStep(const QJsonObject &step) const
    {
        ScrollStep::Hooks hooks;
        QImage initialScreen;
        hooks.stopped = [this]() { return stopped(); };
        hooks.screenSize = [this, &initialScreen]() { QString error; initialScreen = m_visionEngine ? m_visionEngine->captureScreenshot(&error) : QImage(); return initialScreen.size(); };
        hooks.hasRole = [this](const QString &role) { return hasRole(role); };
        hooks.visible = [this, &initialScreen](const QString &role, const QSize &size) -> std::optional<bool> {
            if (!m_visionEngine) return std::nullopt;
            QString error;
            const QImage image = initialScreen.isNull() ? m_visionEngine->captureScreenshot(&error) : initialScreen;
            initialScreen = QImage();
            if (image.isNull() || image.size() != size) return std::nullopt;
            return detectRoleOnImage(role, image).found;
        };
        hooks.command = [this](const QStringList &args) { return adbCommand(args); };
        hooks.sleep = [this](double seconds) { return sleepInterruptible(seconds); };
        hooks.log = [this](const QString &message) { log(message); };
        QString error;
        const bool ok = ScrollStep::run(step, hooks, &error);
        if (!ok && !stopped() && !error.isEmpty()) log("[SCROLL] " + error);
        return ok;
    }

    double policy(const char *key) const {return AutomationConfig::number(m_snapshot.config.automation,QString::fromLatin1(key));}

    WorkerCount readWorker(const QString &key)
    {
        const auto builder=m_snapshot.config.automation.value("builder").toObject().value("asset_id").toString();
        const auto research=m_snapshot.config.automation.value("research").toObject().value("asset_id").toString();
        if(key=="research"&&!builder.isEmpty()&&builder==research){WorkerCount bad;bad.error="Indikator builder dan riset harus memakai aset berbeda.";log(bad.error);return bad;}
        const auto workerCfg=m_snapshot.config.automation.value(key).toObject();
        const auto result=WorkerReader::read(workerCfg,
            captureScreen(),m_assets,m_visionEngine,m_ocrEngine,[this]{return stopped();});
        if(result.valid()) {
            log(QString("[WORKER %1] %2/%3 | %4").arg(key).arg(result.available).arg(result.total)
                .arg(result.ready()?"READY":"BUSY"));
        } else {
            log(QString("[WORKER %1] %2 | asset_id=%3 | crop=%4")
                .arg(key).arg(result.error)
                .arg(workerCfg.value("asset_id").toString().isEmpty()?"EMPTY":"SET")
                .arg(workerCfg.value("rect").toArray().size()==4?"SET":"EMPTY"));
        }
        return result;
    }

    std::optional<bool> upgradeAssetVisible(const QString &id,double timeout)
    {
        const qint64 deadline=QDateTime::currentMSecsSinceEpoch()+qRound64(timeout*1000);
        do {
            if(stopped())return false;
            const auto frame=captureScreen();if(frame.isNull())return std::nullopt;
            QString error;const auto match=m_visionEngine->detectAssetOnImage(id,frame,&error);
            if(!error.isEmpty())return std::nullopt;
            if(match.found)return true;
            if(QDateTime::currentMSecsSinceEpoch()>=deadline)break;
            if(!sleepInterruptible(0.25))return false;
        } while(!stopped());
        return false;
    }

    bool upgradeClickOnce(const QString &id)
    {
        if(stopped())return false;
        const auto found=detectAsset(id);
        return found.found&&!stopped()&&adbClick(found.x,found.y);
    }

    void runUpgradePlans()
    {
        const auto &d=m_snapshot.dashboard;
        int attempted=0;
        for(const auto &kind:AutomationConfig::upgradeOrder(m_snapshot.config.automation)) {
            if(stopped())return;
            const bool enabled=kind=="wall"?d.upgradeWall:kind=="building"?d.upgradeBuilding:kind=="hero"?d.upgradeHero:d.upgradeTroops;
            if(!enabled)continue;
            if(kind=="wall") {
                const int interval=static_cast<int>(policy("wall_check_attacks"));
                if (!AutomationConfig::wallCheckDue(m_completedBattles,m_lastWallCheckBattle,
                                                    m_hasCheckedWallResources,interval)) continue;
                log(QString("[WALL SCHEDULE] Pengecekan Gold/Elixir: %1 attack selesai, interval %2.")
                    .arg(m_completedBattles).arg(interval));
                if (checkHomeResources()) {
                    m_hasCheckedWallResources=true;
                    m_lastWallCheckBattle=m_completedBattles;
                }
                if (m_searchRestartBlocked || stopped()) return;
                continue;
            }
            const auto targets=m_snapshot.config.automation.value("plans").toObject().value(kind).toArray();
            if(targets.isEmpty()){log("[UPGRADE "+kind+"] Belum ada target. Dilewati.");continue;}
            for(const auto &v:targets) {
                const auto target=v.toObject();if(!target.value("enabled").toBool(true))continue;
                if(stopped()||attempted>=static_cast<int>(policy("upgrade_limit")))return;
                // Never open another target from an unknown or stale menu.
                if(!detectRole("attack").found){log("[UPGRADE] Home belum terverifikasi. Hentikan upgrade siklus ini.");return;}
                ++attempted;status("UPGRADE "+kind.toUpper());
                log("[UPGRADE "+kind+"] "+target.value("name").toString());
                UpgradeRunner::Hooks hooks;
                hooks.stopped=[this]{return stopped();};
                hooks.assetExists=[this](const QString &id){const auto *a=m_assets?m_assets->findById(id):nullptr;return a&&a->enabled&&a->existingTemplateCount>0;};
                hooks.checkWorkerEnabled=m_snapshot.config.automation.value("check_worker_before_upgrade").toBool(true);
                hooks.worker=[this,kind]{return readWorker(kind=="troops"?"research":"builder");};
                hooks.click=[this](const QString &id){return upgradeClickOnce(id);};
                hooks.visible=[this](const QString &id,double wait){return upgradeAssetVisible(id,wait);};
                hooks.log=[this](const QString &text){log(text);};
                hooks.navigation=[this](const QJsonObject &s){
                    const auto action=s.value("action").toString();
                    if(action=="WAIT")return sleepInterruptible(s.value("value").toDouble());
                    if(action=="ADB_BACK")return !stopped()&&adbBack();
                    if(ScrollStep::isScroll(action))return adbScrollStep(s);
                    if(action=="CLICK_ASSET")return upgradeClickOnce(s.value("asset_id").toString());
                    if(action=="CLICK_ROLE"){if(stopped())return false;const auto f=detectRole(s.value("role").toString());return f.found&&!stopped()&&adbClick(f.x,f.y);}
                    return false;
                };
                QString error;const auto result=UpgradeRunner::run(target,hooks,&error);
                if(result==UpgradeRunner::Result::Completed)log("[UPGRADE] Mulai upgrade terverifikasi.");
                else {
                    log("[UPGRADE] "+error);
                    if(result==UpgradeRunner::Result::Stopped||result==UpgradeRunner::Result::Uncertain)return;
                    if(result==UpgradeRunner::Result::Unavailable&&!detectRole("attack").found) {
                        // Use the explicit return steps after VERIFY_STARTED, never guess coordinates.
                        bool cleanup=false;
                        for(const auto &v:target.value("steps").toArray()) {
                            const auto step=v.toObject();
                            if(step.value("action")=="VERIFY_STARTED"){cleanup=true;continue;}
                            if(cleanup&&(stopped()||!hooks.navigation(step)))return;
                        }
                    }
                    if(!detectRole("attack").found)return;
                    if(result==UpgradeRunner::Result::Unavailable)break;
                }
            }
        }
    }

    bool prepareWall()
    {
        if (!m_snapshot.wallFlowError.isEmpty()) {
            log("[WALL FLOW] " + m_snapshot.wallFlowError); return false;
        }
        const auto steps=m_snapshot.wallFlow.value("steps").toArray();
        if (steps.isEmpty()) { log("[WALL FLOW] Flow kosong. Upgrade Wall dilewati."); return false; }
        using Result=WallFlowStore::StepResult;
        WallFlowStore::Hooks hooks;
        hooks.stopped=[this]{return stopped();};
        hooks.log=[this](const QString &line){log(line);};
        hooks.execute=[this](const QJsonObject &step) -> Result {
            const auto action=step.value("action").toString().trimmed().toUpper();
            if (action=="CHECK_WORKER") {
                if (!m_snapshot.config.automation.value("check_worker_before_upgrade").toBool(true)) {
                    log("[WORKER builder] Pemeriksaan dilewati (nonaktif di profil).");
                    return Result::Success;
                }
                return readWorker("builder").ready()?Result::Success:Result::Failed;
            }
            if (action=="WAIT") return sleepInterruptible(step.value("value").toDouble())?Result::Success:Result::Failed;
            if (ScrollStep::isScroll(action)) {
                return adbScrollStep(step)?Result::Success:Result::Failed;
            }
            if (action!="CLICK_ROLE") return Result::Failed;
            const auto role=step.value("role").toString().trimmed().toLower();
            if (!hasRole(role)) return Result::Missing;
            const int count=step.value("value").toInt(1);
            for (int click=0;click<count;++click) {
                VisionMatch match;
                for (int attempt=0;attempt<3 && !stopped();++attempt) {
                    const auto screen=captureScreen();
                    if (screen.isNull()) return Result::Failed;
                    match=detectRoleOnImage(role,screen);
                    if (match.found) break;
                    if (attempt<2 && !sleepInterruptible(.35)) return Result::Failed;
                }
                if (stopped()) return Result::Failed;
                if (!match.found) return Result::Missing;
                if (!adbClick(match.x,match.y)) return Result::Failed;
                if (click<count-1 && !sleepInterruptible(.2)) return Result::Failed;
            }
            return Result::Success;
        };
        QString error;
        if (!WallFlowStore::run(steps,hooks,&error)) {
            if (!error.isEmpty()) log("[WALL FLOW] "+error);
            return false;
        }
        return !stopped();
    }

    bool hasRole(
        const QString &role
    ) const
    {
        return !m_snapshot
            .roleAssets
            .value(
                role.trimmed().toLower()
            )
            .isEmpty();
    }

    VisionMatch detectAsset(
        const QString &assetId,
        const QString &scopeOverride =
            QString()
    ) const
    {
        if (!m_visionEngine)
            return VisionMatch();

        QString error;

        return m_visionEngine
            ->detectAsset(
                assetId,
                &error,
                scopeOverride
            );
    }

    VisionMatch detectRoleOnImage(
        const QString &role,
        const QImage &screen
    ) const
    {
        VisionMatch best;

        const QStringList ids =
            m_snapshot
                .roleAssets
                .value(
                    role.trimmed().toLower()
                );

        if (
            ids.isEmpty()
            ||
            !m_visionEngine
            ||
            screen.isNull()
        )
        {
            return best;
        }

        QString error;

        for (
            const QString &assetId :
                ids
        )
        {
            const VisionMatch found =
                m_visionEngine
                    ->detectAssetOnImage(
                        assetId,
                        screen,
                        &error
                    );

            if (
                found.found
                &&
                (
                    !best.found
                    ||
                    found.score
                        >
                    best.score
                )
            )
            {
                best =
                    found;
            }
        }

        return best;
    }

    VisionMatch detectRole(
        const QString &role
    ) const
    {
        VisionMatch best;

        if (!m_visionEngine)
            return best;

        QString error;

        const QImage screen =
            m_visionEngine
                ->captureScreenshot(
                    &error
                );

        if (screen.isNull())
            return best;

        return detectRoleOnImage(
            role,
            screen
        );
    }

    struct RecoveryMatch
    {
        QString role;
        QString name;
        double waitSeconds = 2.0;
        int clickCount = 1;
        VisionMatch match;
    };

    RecoveryMatch detectRecovery() const
    {
        RecoveryMatch result;

        if (!m_visionEngine)
            return result;

        QString error;

        const QImage screen =
            m_visionEngine
                ->captureScreenshot(
                    &error
                );

        if (screen.isNull())
            return result;

        for (const QJsonValue &value : m_snapshot.recoveryButtons)
        {
            if (!value.isObject())
                continue;

            const QJsonObject config = value.toObject();

            if (!config.value("enabled").toBool(true))
                continue;

            const QString role = config.value("role")
                .toString()
                .trimmed()
                .toLower();

            if (role.isEmpty())
                continue;

            const QStringList ids =
                m_snapshot
                    .roleAssets
                    .value(role);

            VisionMatch best;

            for (
                const QString &assetId :
                    ids
            )
            {
                const VisionMatch found =
                    m_visionEngine
                        ->detectAssetOnImage(
                            assetId,
                            screen,
                            &error
                        );

                if (
                    found.found
                    &&
                    (
                        !best.found
                        ||
                        found.score
                            >
                        best.score
                    )
                )
                {
                    best =
                        found;
                }
            }

            if (best.found)
            {
                result.role =
                    role;

                result.name =
                    config
                        .value("name")
                        .toString(
                            roleLabel(role)
                        );

                result.waitSeconds =
                    qBound(
                        0.0,
                        config
                            .value("wait_seconds")
                            .toDouble(2.0),
                        60.0
                    );

                result.clickCount =
                    qBound(
                        1,
                        config
                            .value("click_count")
                            .toInt(1),
                        3
                    );

                result.match =
                    best;

                return result;
            }
        }

        return result;
    }

    bool clickRole(
        const QString &role,
        bool required,
        int retries,
        double delay
    )
    {
        if (
            m_snapshot
                .roleAssets
                .value(role)
                .isEmpty()
        )
        {
            if (required)
            {
                log(
                    QString(
                        "❌ [VISION] Role '%1' belum punya asset."
                    )
                    .arg(
                        roleLabel(role)
                    )
                );
            }

            return false;
        }

        retries =
            std::max(
                1,
                retries
            );

        for (
            int attempt = 0;
            attempt < retries;
            ++attempt
        )
        {
            if (stopped())
                return false;

            const VisionMatch found =
                detectRole(role);

            if (found.found)
            {
                if (stopped() || !adbClick(found.x, found.y)) {
                    log("[VISION] Perintah tap ADB gagal: " + roleLabel(role));
                    return false;
                }

                log(
                    QString(
                        "   🖼️ [VISION] %1 @ (%2, %3) score=%4"
                    )
                    .arg(
                        roleLabel(role)
                    )
                    .arg(found.x)
                    .arg(found.y)
                    .arg(
                        found.score,
                        0,
                        'f',
                        3
                    )
                );

                return true;
            }

            if (
                attempt
                <
                retries - 1
            )
            {
                if (
                    !sleepInterruptible(
                        delay
                    )
                )
                {
                    return false;
                }
            }
        }

        if (
            recoverCocForegroundIfNeeded()
        )
        {
            if (
                !sleepInterruptible(
                    0.5
                )
            )
            {
                return false;
            }

            const VisionMatch found =
                detectRole(role);

            if (found.found)
            {
                if (stopped() || !adbClick(found.x, found.y)) {
                    log("[VISION] Perintah tap ADB gagal: " + roleLabel(role));
                    return false;
                }

                log(
                    QString(
                        "   🖼️ [VISION] %1 @ (%2, %3) score=%4 [after foreground recovery]"
                    )
                    .arg(
                        roleLabel(role)
                    )
                    .arg(found.x)
                    .arg(found.y)
                    .arg(
                        found.score,
                        0,
                        'f',
                        3
                    )
                );

                return true;
            }
        }

        if (required)
        {
            log(
                QString(
                    "❌ [VISION] %1 tidak terdeteksi di layar."
                )
                .arg(
                    roleLabel(role)
                )
            );
        }

        return false;
    }

    VisionMatch waitForRole(
        const QString &role,
        double timeout
    ) const
    {
        timeout =
            std::max(
                0.5,
                timeout
            );

        const qint64 deadline =
            QDateTime::currentMSecsSinceEpoch()
            +
            static_cast<qint64>(
                timeout * 1000.0
            );

        while (
            QDateTime::currentMSecsSinceEpoch()
            <
            deadline
            &&
            !stopped()
        )
        {
            const VisionMatch found =
                detectRole(role);

            if (found.found)
                return found;

            if (
                !sleepInterruptible(
                    0.25
                )
            )
            {
                break;
            }
        }

        return VisionMatch();
    }

    VisionMatch waitForAsset(
        const QString &assetId,
        double timeout
    ) const
    {
        timeout =
            std::max(
                0.5,
                timeout
            );

        const qint64 deadline =
            QDateTime::currentMSecsSinceEpoch()
            +
            static_cast<qint64>(
                timeout * 1000.0
            );

        while (
            QDateTime::currentMSecsSinceEpoch()
            <
            deadline
            &&
            !stopped()
        )
        {
            const VisionMatch found =
                detectAsset(
                    assetId,
                    "full"
                );

            if (found.found)
                return found;

            if (
                !sleepInterruptible(
                    0.25
                )
            )
            {
                break;
            }
        }

        return VisionMatch();
    }

    QString foregroundPackage() const
    {
        struct Probe
        {
            QStringList command;
            QStringList markers;
        };

        const QList<Probe> probes = {
            {
                {
                    "shell",
                    "dumpsys",
                    "window",
                    "windows"
                },
                {
                    "mCurrentFocus",
                    "mFocusedApp"
                }
            },
            {
                {
                    "shell",
                    "dumpsys",
                    "activity",
                    "activities"
                },
                {
                    "mResumedActivity",
                    "topResumedActivity",
                    "ResumedActivity"
                }
            }
        };

        const QRegularExpression packageRegex(
            R"(\b([A-Za-z][A-Za-z0-9._]+)/(?:[A-Za-z0-9._$]+))"
        );

        for (
            const Probe &probe :
                probes
        )
        {
            const QString output =
                adbOutput(
                    probe.command,
                    6000
                );

            if (output.isEmpty())
                continue;

            const QStringList lines =
                output.split('\n');

            for (
                const QString &line :
                    lines
            )
            {
                bool markerFound =
                    false;

                for (
                    const QString &marker :
                        probe.markers
                )
                {
                    if (
                        line.contains(
                            marker
                        )
                    )
                    {
                        markerFound =
                            true;
                        break;
                    }
                }

                if (!markerFound)
                    continue;

                const QRegularExpressionMatch match =
                    packageRegex.match(
                        line
                    );

                if (match.hasMatch())
                {
                    return match
                        .captured(1);
                }
            }
        }

        return QString();
    }

    bool anyHomeFlowAnchorVisible() const
    {
        if (!m_visionEngine)
            return false;

        QString error;
        const QImage screen =
            m_visionEngine->captureScreenshot(&error);

        if (screen.isNull())
        {
            log(
                QString(
                    "   ⚠️ [COC RECOVERY] Screenshot anchor gagal: %1"
                )
                .arg(error)
            );
            return false;
        }

        // v29: one screenshot, several known home/recovery anchors. This is used
        // only after repeated Home Flow failures, not during normal transitions.
        const QStringList anchorRoles = {
            "attack",
            "multiplayer",
            "rank_multiplayer",
            "start_search",
            "return_home",
            "try_again",
            "reload_game",
            "close_popup",
            "ok_popup"
        };

        for (const QString &role : anchorRoles)
        {
            if (!hasRole(role))
                continue;

            const VisionMatch found =
                detectRoleOnImage(role, screen);

            if (found.found)
            {
                log(
                    QString(
                        "   👁️ [COC RECOVERY] Anchor masih terlihat: %1"
                    )
                    .arg(roleLabel(role))
                );
                return true;
            }
        }

        return false;
    }

    bool waitForAttackAfterColdLaunch(double timeoutSeconds = 30.0)
    {
        if (!hasRole("attack"))
        {
            log(
                "❌ [COC RECOVERY] Attack Button belum punya asset. "
                "Validasi startup 30 detik tidak dapat dilakukan."
            );
            return false;
        }

        const qint64 startedAt =
            QDateTime::currentMSecsSinceEpoch();
        const qint64 deadline =
            startedAt
            + static_cast<qint64>(
                std::max(1.0, timeoutSeconds) * 1000.0
            );

        int lastLoggedBucket = -1;

        while (
            QDateTime::currentMSecsSinceEpoch() < deadline
            && !stopped()
        )
        {
            const VisionMatch attack =
                detectRole("attack");

            if (attack.found)
            {
                log(
                    QString(
                        "✅ [COC RECOVERY] Attack Button ditemukan di (%1, %2), score=%3. CoC siap."
                    )
                    .arg(attack.x)
                    .arg(attack.y)
                    .arg(attack.score, 0, 'f', 3)
                );
                return true;
            }

            const qint64 elapsedMs =
                QDateTime::currentMSecsSinceEpoch()
                - startedAt;
            const int bucket =
                static_cast<int>(elapsedMs / 5000);

            if (bucket != lastLoggedBucket)
            {
                lastLoggedBucket = bucket;
                log(
                    QString(
                        "[COC RECOVERY] Menunggu Attack Button... %1 s"
                    )
                    .arg(
                        std::min(
                            static_cast<int>(timeoutSeconds),
                            static_cast<int>(elapsedMs / 1000)
                        )
                    )
                );
            }

            if (!sleepInterruptible(1.0))
                return false;
        }

        if (!stopped())
        {
            log(
                "[COC RECOVERY] Batas tunggu Attack Button tercapai."
            );
        }

        return false;
    }

    bool coldRecoverCocToAttack(const QString &reason)
    {
        if (stopped())
            return false;

        status("RECOVER COC");
        log(
            QString(
                "⚠️ [COC RECOVERY] Hard recovery dimulai: %1"
            )
            .arg(reason)
        );

        if (!adbOnlineForAutoRestart())
        {
            log(
                "🛑 [COC RECOVERY] ADB tidak berstatus device. Hard recovery dibatalkan."
            );
            return false;
        }

        noteRecoveryAction();
        log(
            "   🧹 [COC RECOVERY] Bersihkan app/tab/background emulator..."
        );

        // Return to launcher first so the current ad/browser/app becomes a
        // background task. Then force-stop user-installed apps and ask Android
        // to kill remaining cached/background processes. System/launcher apps
        // are intentionally not mass-stopped.
        adbCommand(
            {"shell", "input", "keyevent", "3"},
            5000
        );
        sleepInterruptible(0.25);

        const QString packagesOutput =
            adbOutput(
                {"shell", "pm", "list", "packages", "-3"},
                10000
            );

        int stoppedPackages = 0;
        const QStringList packageLines =
            packagesOutput.split(
                '\n',
                Qt::SkipEmptyParts
            );

        for (QString line : packageLines)
        {
            if (stopped())
                return false;

            line = line.trimmed();
            if (!line.startsWith("package:"))
                continue;

            const QString packageName =
                line.mid(8).trimmed();

            if (packageName.isEmpty())
                continue;

            if (
                adbCommand(
                    {"shell", "am", "force-stop", packageName},
                    5000
                )
            )
            {
                ++stoppedPackages;
            }
        }

        // CoC is force-stopped explicitly even when pm -3 output is unusual on
        // a specific emulator image.
        adbCommand(
            {"shell", "am", "force-stop", CocPackage},
            5000
        );
        adbCommand(
            {"shell", "am", "kill-all"},
            8000
        );
        adbCommand(
            {"shell", "input", "keyevent", "3"},
            5000
        );

        log(
            QString(
                "   🧹 [COC RECOVERY] %1 app user di-force-stop; background Android dibersihkan."
            )
            .arg(stoppedPackages)
        );

        if (stopped())
            return false;

        if (!sleepInterruptible(0.75))
            return false;

        log(
            "   ▶ [COC RECOVERY] Buka ulang Clash of Clans..."
        );

        if (
            !adbCommand(
                {
                    "shell",
                    "monkey",
                    "-p",
                    CocPackage,
                    "-c",
                    "android.intent.category.LAUNCHER",
                    "1"
                },
                10000
            )
        )
        {
            log(
                "❌ [COC RECOVERY] Perintah launch Clash of Clans gagal."
            );
            return false;
        }

        log(
            "[COC RECOVERY] Menunggu Attack Button sesuai batas waktu otomasi..."
        );

        return waitForAttackAfterColdLaunch(policy("cold_launch_wait"));
    }

    bool bringCocToForeground()
    {
        noteRecoveryAction();
        log(
            "   ↻ [FOREGROUND] Membawa Clash of Clans kembali ke depan..."
        );

        adbCommand(
            {
                "shell",
                "monkey",
                "-p",
                CocPackage,
                "-c",
                "android.intent.category.LAUNCHER",
                "1"
            }
        );

        log(
            "   ⏳ [FOREGROUND] Menunggu Clash of Clans siap 15 detik..."
        );

        if (
            !sleepInterruptible(
                15.0
            )
        )
        {
            return false;
        }

        const QString active =
            foregroundPackage();

        if (
            active
            ==
            CocPackage
        )
        {
            log(
                "   ✅ [FOREGROUND] Clash of Clans aktif kembali."
            );

            return true;
        }

        if (!active.isEmpty())
        {
            log(
                QString(
                    "   ⚠️ [FOREGROUND] App aktif masih '%1'."
                )
                .arg(active)
            );
        }
        else
        {
            log(
                "   ⚠️ [FOREGROUND] Status foreground belum dapat diverifikasi."
            );
        }

        return false;
    }

    bool recoverCocForegroundIfNeeded()
    {
        const QString active =
            foregroundPackage();

        if (
            active.isEmpty()
            ||
            active
            ==
            CocPackage
        )
        {
            return false;
        }

        log(
            QString(
                "⚠️ [FOREGROUND] Terdeteksi app lain di emulator: %1"
            )
            .arg(active)
        );

        const bool foregroundRestored =
            bringCocToForeground();

        // v29: bila recovery setelah tab/iklan gagal membawa CoC kembali,
        // jangan berhenti pada state kosong. Selama ADB masih online, bersihkan
        // app/background emulator, cold-launch CoC, lalu tunggu Attack Button.
        if (!foregroundRestored && !stopped())
        {
            log(
                "⚠️ [FOREGROUND] CoC belum kembali setelah recovery 15 detik."
            );

            if (adbOnlineForAutoRestart())
            {
                coldRecoverCocToAttack(
                    "Foreground/ad recovery gagal menemukan Clash of Clans"
                );
            }
            else
            {
                log(
                    "🛑 [FOREGROUND] ADB tidak online; cold recovery tidak dijalankan."
                );
            }
        }

        // Return true means a foreign foreground app was detected and the caller
        // should restart its logical step from a safe point.
        return true;
    }

    bool checkAndRecover()
    {
        const RecoveryMatch recovery =
            detectRecovery();

        if (
            recovery.role.isEmpty()
            ||
            !recovery.match.found
        )
        {
            return false;
        }

        noteRecoveryAction();
        log(
            QString(
                "⚠️ [RECOVER] %1 ditemukan di (%2, %3); klik %4x"
            )
            .arg(
                recovery.name.isEmpty()
                    ? roleLabel(recovery.role)
                    : recovery.name
            )
            .arg(recovery.match.x)
            .arg(recovery.match.y)
            .arg(recovery.clickCount)
        );

        for (int click = 0; click < recovery.clickCount; ++click)
        {
            adbClick(
                recovery.match.x,
                recovery.match.y
            );

            if (
                click + 1 < recovery.clickCount
                &&
                !sleepInterruptible(1.0)
            )
            {
                return true;
            }
        }

        log(
            QString(
                "   -> Menunggu %1s..."
            )
            .arg(
                recovery.waitSeconds,
                0,
                'g',
                4
            )
        );

        sleepInterruptible(
            recovery.waitSeconds
        );

        return true;
    }

    QString findMemucExecutable() const
    {
        QStringList candidates;

        const QFileInfo adbFile(
            adbPath()
        );

        if (!adbFile.absolutePath().isEmpty())
        {
            candidates.append(
                QDir(
                    adbFile.absolutePath()
                )
                .filePath(
                    "memuc.exe"
                )
            );

            candidates.append(
                QDir(
                    adbFile.absolutePath()
                )
                .filePath(
                    "memuc"
                )
            );
        }

        const QString pathExe =
            QStandardPaths::
                findExecutable(
                    "memuc.exe"
                );

        if (!pathExe.isEmpty())
            candidates.append(pathExe);

        const QString pathPlain =
            QStandardPaths::
                findExecutable(
                    "memuc"
                );

        if (!pathPlain.isEmpty())
            candidates.append(
                pathPlain
            );

        const QProcessEnvironment environment =
            QProcessEnvironment::
                systemEnvironment();

        candidates.append(
            QDir(
                environment.value(
                    "ProgramFiles",
                    R"(C:\Program Files)"
                )
            )
            .filePath(
                "Microvirt/MEmu/memuc.exe"
            )
        );

        candidates.append(
            QDir(
                environment.value(
                    "ProgramFiles(x86)",
                    R"(C:\Program Files (x86))"
                )
            )
            .filePath(
                "Microvirt/MEmu/memuc.exe"
            )
        );

        for (
            const QString &candidate :
                candidates
        )
        {
            if (
                !candidate.isEmpty()
                &&
                QFileInfo(candidate)
                    .isFile()
            )
            {
                return QFileInfo(candidate)
                    .absoluteFilePath();
            }
        }

        return QString();
    }

    int memuVmIndex(
        const QString &memuc
    ) const
    {
        const int port =
            m_snapshot
                .config
                .port;

        const int delta =
            port - 21503;

        if (
            delta >= 0
            &&
            delta % 10 == 0
        )
        {
            return delta / 10;
        }

        // Do not guess the VM from the sole running emulator: it may belong to the other worker.
        Q_UNUSED(memuc);
        return -1;
    }

    bool zoomOutHomeBeforeAttack(
        int steps = 6
    )
    {
        // Custom Protocol B is opt-in. Legacy ADB_PINCH remains disabled.
        if (m_snapshot.config.automation.value("zoom_method").toString()=="CUSTOM_PINCH") {
            QString error;
            const QImage screenshot=m_visionEngine ? m_visionEngine->captureScreenshot(&error) : QImage();
            if(screenshot.isNull()) { log("[CUSTOM PINCH] Screenshot gagal: "+error);return false; }
            ZoomStep::HostHooks hooks;
            hooks.stopped=[this](){return stopped();};
            hooks.sleep=[this](double seconds){return sleepInterruptible(seconds);};
            hooks.log=[this](const QString &message){log(message);};
            const bool ok=CustomPinch::run(adbPath(),adbDevice(),screenshot.size(),m_snapshot.config.automation,steps,hooks,&error);
            if(!ok&&!stopped())log("[CUSTOM PINCH] "+error);
            return ok;
        }
        const QString memuc =
            findMemucExecutable();

        if (memuc.isEmpty())
        {
            log(
                "   ⚠️ [MAP] memuc.exe tidak ditemukan. Zoom out dilewati."
            );

            return false;
        }

        const int vmIndex =
            memuVmIndex(memuc);

        if (vmIndex < 0)
        {
            log(
                "   ⚠️ [MAP] Instance MEmu tidak bisa ditentukan. Zoom out dilewati."
            );

            return false;
        }

        log(
            QString(
                "   🔍 [MAP] Zoom out Home via MEmu (instance %1)..."
            )
            .arg(vmIndex)
        );

        if (m_snapshot.config.automation.value("zoom_method").toString()=="MEMU_WHEEL")
        {
            QString captureError;
            const QImage screenshot=m_visionEngine ? m_visionEngine->captureScreenshot(&captureError) : QImage();
            if(screenshot.isNull()) {
                log("[ZOOM CURSOR] Screenshot CoC gagal: " + captureError);
                return false;
            }
            ZoomStep::HostHooks hooks;
            hooks.stopped=[this](){return stopped();};
            hooks.sleep=[this](double seconds){return sleepInterruptible(seconds);};
            hooks.log=[this](const QString &message){log(message);};
            QString error;
            const bool ok=ZoomStep::ctrlWheelZoom(memuc,vmIndex,screenshot.size(),
                m_snapshot.config.automation,steps,hooks,&error);
            if(!ok && !stopped())log("[ZOOM CURSOR] " + error + " (tidak memakai ADB pinch).");
            return ok;
        }

        bool success = false;

        for (
            int index = 0;
            index < std::max(1, steps);
            ++index
        )
        {
            if (stopped())
                return false;

            int exitCode = -1;

            if (
                process(
                    memuc,
                    {
                        "zoomout",
                        "-i",
                        QString::number(
                            vmIndex
                        )
                    },
                    5000,
                    nullptr,
                    nullptr,
                    &exitCode
                )
                &&
                exitCode == 0
            )
            {
                success = true;
            }

            if (
                !sleepInterruptible(
                    policy("zoom_step_delay_ms") / 1000.0
                )
            )
            {
                return false;
            }
        }

        if (success)
        {
            sleepInterruptible(
                policy("zoom_settle_ms") / 1000.0
            );

            log(
                "   ✅ [MAP] Zoom out selesai. Lanjut klik Attack."
            );

            return true;
        }

        log(
            "   ⚠️ [MAP] Perintah zoom out MEmu gagal. Flow tetap dilanjutkan."
        );

        return false;
    }

    bool rankMultiplayerTransition()
    {
        const VisionMatch rank =
            detectRole(
                "rank_multiplayer"
            );

        if (rank.found)
        {
            adbClick(
                rank.x,
                rank.y
            );

            log(
                QString(
                    "   🖼️ [VISION] Rank Multiplayer Button @ (%1, %2) score=%3"
                )
                .arg(rank.x)
                .arg(rank.y)
                .arg(
                    rank.score,
                    0,
                    'f',
                    3
                )
            );

            return true;
        }

        log(
            "   ⚠️ [RANK] Rank Multiplayer Button tidak ditemukan. Cek Completed Button..."
        );

        if (
            !sleepInterruptible(
                0.5
            )
        )
        {
            return false;
        }

        VisionMatch completed;

        if (
            !m_snapshot
                .roleAssets
                .value(
                    "rank_completed"
                )
                .isEmpty()
        )
        {
            completed =
                detectRole(
                    "rank_completed"
                );
        }

        if (completed.found)
        {
            adbClick(
                completed.x,
                completed.y
            );

            log(
                QString(
                    "   🖼️ [VISION] Completed Button @ (%1, %2) score=%3"
                )
                .arg(completed.x)
                .arg(completed.y)
                .arg(
                    completed.score,
                    0,
                    'f',
                    3
                )
            );

            const QString nextMode =
                normalizedRankNext(
                    m_snapshot
                        .dashboard
                        .rankCompletedNextMode
                );

            m_runtimeMode =
                nextMode;

            log(
                QString(
                    "   ✅ [RANK] Completed terdeteksi. Runtime dialihkan ke %1."
                )
                .arg(
                    nextMode
                )
            );

            status(
                QString(
                    "%1 (RANK COMPLETED)"
                )
                .arg(
                    nextMode
                )
            );

            if (
                !sleepInterruptible(
                    0.5
                )
            )
            {
                return false;
            }

            VisionMatch normal;

            if (
                !m_snapshot
                    .roleAssets
                    .value(
                        "multiplayer"
                    )
                    .isEmpty()
            )
            {
                normal =
                    detectRole(
                        "multiplayer"
                    );
            }

            if (normal.found)
            {
                adbClick(
                    normal.x,
                    normal.y
                );

                log(
                    QString(
                        "   🖼️ [VISION] Multiplayer Button @ (%1, %2) score=%3"
                    )
                    .arg(normal.x)
                    .arg(normal.y)
                    .arg(
                        normal.score,
                        0,
                        'f',
                        3
                    )
                );

                log(
                    QString(
                        "   🏠 [RANK→%1] Step Multiplayer diganti ke Multiplayer Button normal."
                    )
                    .arg(
                        m_runtimeMode
                    )
                );

                return true;
            }

            log(
                QString(
                    "   ⚠️ [RANK→%1] Multiplayer Button normal belum terlihat. Cek recovery popup..."
                )
                .arg(
                    m_runtimeMode
                )
            );

            if (
                !sleepInterruptible(
                    0.5
                )
            )
            {
                return false;
            }

            if (checkAndRecover())
            {
                if (
                    !sleepInterruptible(
                        0.5
                    )
                )
                {
                    return false;
                }

                normal =
                    detectRole(
                        "multiplayer"
                    );

                if (normal.found)
                {
                    adbClick(
                        normal.x,
                        normal.y
                    );

                    log(
                        QString(
                            "   🖼️ [VISION] Multiplayer Button @ (%1, %2) score=%3"
                        )
                        .arg(normal.x)
                        .arg(normal.y)
                        .arg(
                            normal.score,
                            0,
                            'f',
                            3
                        )
                    );

                    log(
                        QString(
                            "   🏠 [RANK→%1] Multiplayer Button berhasil setelah recovery."
                        )
                        .arg(
                            m_runtimeMode
                        )
                    );

                    return true;
                }
            }

            log(
                QString(
                    "   ⚠️ [RANK→%1] Multiplayer belum ditemukan. Lanjut ke step flow berikutnya."
                )
                .arg(
                    m_runtimeMode
                )
            );

            return true;
        }

        log(
            "   ⚠️ [RANK] Completed Button tidak ditemukan. Cek recovery popup..."
        );

        if (
            !sleepInterruptible(
                0.5
            )
        )
        {
            return false;
        }

        if (checkAndRecover())
        {
            log(
                "   ↻ [RANK] Recovery dijalankan. Lanjut ke step flow berikutnya."
            );
        }
        else
        {
            log(
                "   ℹ️ [RANK] Rank Multiplayer / Completed tidak ada. Lanjut ke step flow berikutnya."
            );
        }

        return true;
    }

    QString assetIdByName(
        const QString &name
    ) const
    {
        const QString wanted =
            name
                .trimmed()
                .toLower();

        if (wanted.isEmpty())
            return QString();

        for (
            auto it =
                m_snapshot
                    .assetNames
                    .constBegin();
            it
                !=
            m_snapshot
                .assetNames
                .constEnd();
            ++it
        )
        {
            if (
                it.value()
                    .trimmed()
                    .toLower()
                ==
                wanted
            )
            {
                return it.key();
            }
        }

        return QString();
    }

    bool executeCustomSteps(const QJsonObject &flow)
    {
        const QJsonArray steps = flow.value("steps").toArray();
        const QString flowName = flow.value("name").toString(flow.value("id").toString());
        for (int index = 0; index < steps.size(); ++index) {
            if (stopped()) return false;
            if (!steps.at(index).isObject()) continue;
            const QJsonObject step = steps.at(index).toObject();
            const QString action = step.value("action").toString().trimmed().toUpper();
            const QString role = step.value("role").toString().trimmed().toLower();
            const QString assetId = step.value("asset_id").toString().trimmed();
            const QString targetFlowId = step.value("flow_id").toString().trimmed();
            const double value = jsonNumber(step.value("value"), 1.0);

            // v33 backward compatibility: sebelum field skippable ada,
            // CLICK_ROLE / CLICK_ASSET memang skip jika visual tidak ditemukan.
            const bool legacySkippable = action == "CLICK_ROLE" || action == "CLICK_ASSET";
            const bool skippable = step.contains("skippable")
                ? step.value("skippable").toBool(false)
                : legacySkippable;

            log(QString("   [CUSTOM %1/%2] %3  •  %4")
                    .arg(index + 1)
                    .arg(steps.size())
                    .arg(action, skippable ? "SKIPPABLE" : "REQUIRED"));

            const auto failOrSkip = [&](const QString &reason) -> bool {
                if (stopped()) return false;
                // Step hanya boleh di-skip bila transport ADB masih sehat. Jika ADB
                // putus, biarkan flow gagal agar recovery/auto-restart yang menangani.
                if (!adbOnlineForAutoRestart()) {
                    log(QString("   ❌ [CUSTOM] %1 | ADB tidak online.").arg(reason));
                    return false;
                }
                if (skippable) {
                    log(QString("   ↪ [CUSTOM] %1 | step dilewati.").arg(reason));
                    return true;
                }
                log(QString("   ❌ [CUSTOM] %1 | REQUIRED, flow dihentikan.").arg(reason));
                return false;
            };

            if (action == "WAIT") {
                if (!sleepInterruptible(value)) return false;
                continue;
            }
            if (action == "ZOOM_OUT") {
                const int zoomSteps = std::clamp(static_cast<int>(value), 1, 20);
                if (!zoomOutHomeBeforeAttack(zoomSteps)) {
                    if (failOrSkip("ZOOM_OUT gagal")) continue;
                    return false;
                }
                continue;
            }
            if (ScrollStep::isScroll(action)) {
                if (!adbScrollStep(step)) {
                    if (failOrSkip(QString("%1 gagal").arg(action))) continue;
                    return false;
                }
                continue;
            }
            if (action == "ADB_BACK") {
                const int count = std::max(1, static_cast<int>(value));
                bool failed = false;
                for (int i = 0; i < count; ++i) {
                    if (!adbBack()) { failed = true; break; }
                    if (i < count - 1 && !sleepInterruptible(0.25)) return false;
                }
                if (failed) {
                    if (failOrSkip("ADB_BACK gagal")) continue;
                    return false;
                }
                continue;
            }
            if (action == "CLICK_ROLE") {
                if (role.isEmpty()) {
                    if (failOrSkip("CLICK_ROLE tidak punya role")) continue;
                    return false;
                }
                const int count = std::max(1, static_cast<int>(value));
                bool missing = false;
                for (int click = 0; click < count; ++click) {
                    if (!clickRole(role, false, 3, 0.4)) { missing = true; break; }
                    if (click < count - 1 && !sleepInterruptible(0.20)) return false;
                }
                if (missing) {
                    if (failOrSkip(QString("Role '%1' tidak ditemukan").arg(role))) continue;
                    return false;
                }
                continue;
            }
            if (action == "CLICK_ASSET") {
                if (assetId.isEmpty()) {
                    if (failOrSkip("CLICK_ASSET tidak punya asset")) continue;
                    return false;
                }
                const int count = std::max(1, static_cast<int>(value));
                bool missing = false;
                for (int click = 0; click < count; ++click) {
                    const VisionMatch found = detectAsset(assetId, "full");
                    if (!found.found) { missing = true; break; }
                    if (!adbClick(found.x, found.y)) return false;
                    if (click < count - 1 && !sleepInterruptible(0.20)) return false;
                }
                if (missing) {
                    if (failOrSkip(QString("Asset '%1' tidak ditemukan")
                            .arg(m_snapshot.assetNames.value(assetId, assetId)))) continue;
                    return false;
                }
                continue;
            }
            if (action == "WAIT_ROLE") {
                if (role.isEmpty()) {
                    if (failOrSkip("WAIT_ROLE tidak punya role")) continue;
                    return false;
                }
                if (!waitForRole(role, value).found) {
                    if (failOrSkip(QString("Timeout menunggu role '%1'").arg(role))) continue;
                    return false;
                }
                continue;
            }
            if (action == "WAIT_ASSET") {
                if (assetId.isEmpty()) {
                    if (failOrSkip("WAIT_ASSET tidak punya asset")) continue;
                    return false;
                }
                if (!waitForAsset(assetId, value).found) {
                    if (failOrSkip(QString("Timeout menunggu asset '%1'")
                            .arg(m_snapshot.assetNames.value(assetId, assetId)))) continue;
                    return false;
                }
                continue;
            }
            if (action == "RUN_FLOW") {
                if (targetFlowId.isEmpty()) {
                    if (failOrSkip("RUN_FLOW belum punya target")) continue;
                    return false;
                }
                if (!runCustomFlowById(targetFlowId)) {
                    if (failOrSkip(QString("RUN_FLOW '%1' gagal")
                            .arg(CustomFlowStore::flowName(m_snapshot.customFlowRoot, targetFlowId)))) continue;
                    return false;
                }
                continue;
            }

            if (failOrSkip(QString("Action '%1' tidak dikenal di flow '%2'").arg(action, flowName)))
                continue;
            return false;
        }
        return !stopped();
    }

    bool runAfterFlowTriggers(const QString &completedFlowId)
    {
        if (completedFlowId.trimmed().isEmpty()) return true;
        const QJsonArray flows = m_snapshot.customFlowRoot.value("flows").toArray();
        for (const QJsonValue &value : flows) {
            if (stopped()) return false;
            const QJsonObject flow = value.toObject();
            if (!flow.value("enabled").toBool(true)) continue;
            if (flow.value("trigger_type").toString().trimmed().toUpper() != "AFTER_FLOW") continue;
            if (flow.value("after_flow_id").toString().trimmed() != completedFlowId) continue;
            const QString id = flow.value("id").toString().trimmed();
            if (id.isEmpty()) continue;
            log(QString("   ↳ [FLOW TRIGGER] Setelah %1 → %2")
                    .arg(CustomFlowStore::flowName(m_snapshot.customFlowRoot, completedFlowId),
                         flow.value("name").toString(id)));
            if (!runCustomFlowById(id)) return false;
        }
        return true;
    }

    bool runCustomFlowById(const QString &flowId)
    {
        const QString id = flowId.trimmed();
        if (id.isEmpty()) return false;
        if (m_customCallStack.contains(id)) {
            log(QString("❌ [CUSTOM FLOW] Runtime cycle diblokir pada '%1'.").arg(id));
            return false;
        }

        const QJsonObject flow = CustomFlowStore::flowById(m_snapshot.customFlowRoot, id);
        if (flow.isEmpty()) {
            log(QString("❌ [CUSTOM FLOW] Flow '%1' tidak ditemukan.").arg(id));
            return false;
        }
        if (!flow.value("enabled").toBool(true)) {
            log(QString("↪ [CUSTOM FLOW] '%1' disabled. Skip.").arg(flow.value("name").toString(id)));
            return true;
        }

        m_customCallStack.insert(id);
        log(QString("\n[CUSTOM FLOW] ▶ %1").arg(flow.value("name").toString(id)));
        bool ok = executeCustomSteps(flow);
        if (ok) ok = runAfterFlowTriggers(id);
        if (ok && flow.value("after_complete").toString().trimmed().toUpper() == "RUN_FLOW") {
            const QString next = flow.value("next_flow_id").toString().trimmed();
            if (!next.isEmpty()) {
                log(QString("   ↳ [AFTER COMPLETE] RUN FLOW → %1")
                        .arg(CustomFlowStore::flowName(m_snapshot.customFlowRoot, next)));
                ok = runCustomFlowById(next);
            }
        }
        log(QString("[CUSTOM FLOW] %1 %2")
                .arg(ok ? "✓" : "✗", flow.value("name").toString(id)));
        m_customCallStack.remove(id);
        return ok;
    }

    bool runFindEnemyFlowOnce()
    {
        const bool isRankFlow =
            m_runtimeMode
            ==
            "RANK";

        QJsonArray flow =
            isRankFlow
                ? m_snapshot.rankFlow
                : m_snapshot.normalFlow;

        if (flow.isEmpty())
        {
            flow =
                isRankFlow
                    ? defaultRankFlow()
                    : defaultNormalFlow();
        }

        log(
            isRankFlow
                ? "\n[RANK FLOW] Menjalankan Flow Rank..."
                : "\n[HOME FLOW] Menjalankan Flow Biasa..."
        );

        bool explicitZoomOutDone = false;

        for (
            int index = 0;
            index < flow.size();
            ++index
        )
        {
            if (stopped())
                return false;

            if (!flow.at(index).isObject())
                continue;

            const QJsonObject step =
                flow.at(index)
                    .toObject();

            ParsedAction parsed =
                normalizeHomeFlowAction(
                    step.value("action")
                        .toString(),
                    step.value("label")
                        .toString()
                );

            QString role =
                step.value("role")
                    .toString()
                    .trimmed()
                    .toLower();

            QString assetId =
                step.value("asset_id")
                    .toString()
                    .trimmed();

            const QJsonValue rawValue =
                step.value("value");

            if (
                (
                    parsed.action
                    ==
                    "CLICK_ROLE"
                    ||
                    parsed.action
                    ==
                    "CLICK_ASSET"
                )
                &&
                role.isEmpty()
                &&
                assetId.isEmpty()
                &&
                !parsed.label.isEmpty()
            )
            {
                const QString migratedAsset =
                    assetIdByName(
                        parsed.label
                    );

                if (!migratedAsset.isEmpty())
                {
                    assetId =
                        migratedAsset;

                    parsed.action =
                        "CLICK_ASSET";
                }
            }

            if (
                parsed.action
                ==
                "CLICK_ROLE"
                &&
                role.isEmpty()
                &&
                !assetId.isEmpty()
            )
            {
                parsed.action =
                    "CLICK_ASSET";
            }

            QString logName =
                parsed.action;

            if (!parsed.label.isEmpty())
            {
                logName +=
                    " • "
                    +
                    parsed.label;
            }

            log(
                QString(
                    "   [HOME FLOW %1] %2"
                )
                .arg(
                    index + 1,
                    2,
                    10,
                    QLatin1Char('0')
                )
                .arg(logName)
            );

            if (
                parsed.action
                ==
                "WAIT"
            )
            {
                const double waitSeconds =
                    jsonNumber(
                        rawValue,
                        0.0
                    );

                if (
                    !sleepInterruptible(
                        waitSeconds
                    )
                )
                {
                    return false;
                }

                continue;
            }

            if (parsed.action == "ZOOM_OUT")
            {
                const int steps = std::clamp(
                    static_cast<int>(jsonNumber(rawValue, 6.0)), 1, 20);
                if (!zoomOutHomeBeforeAttack(steps))
                    return false;
                explicitZoomOutDone = true;
                continue;
            }

            if (ScrollStep::isScroll(parsed.action))
            {
                QJsonObject scroll = step;
                scroll["action"] = parsed.action;
                if (!adbScrollStep(scroll)) return false;
                continue;
            }

            if (
                parsed.action
                ==
                "CLICK_ROLE"
            )
            {
                if (role.isEmpty())
                {
                    log(
                        "   ❌ [HOME FLOW] CLICK_ROLE tidak punya role."
                    );

                    return false;
                }

                if (
                    role
                    ==
                    "attack"
                    &&
                    !explicitZoomOutDone
                    && m_snapshot.config.automation.value("auto_zoom").toBool(true)
                )
                {
                    zoomOutHomeBeforeAttack(static_cast<int>(policy("zoom_steps")));
                }

                if (
                    m_runtimeMode
                    ==
                    "RANK"
                    &&
                    role
                    ==
                    "rank_multiplayer"
                )
                {
                    if (
                        !rankMultiplayerTransition()
                    )
                    {
                        return false;
                    }

                    continue;
                }

                const int clickCount =
                    std::max(
                        1,
                        static_cast<int>(
                            jsonNumber(
                                rawValue,
                                1.0
                            )
                        )
                    );

                for (
                    int click = 0;
                    click < clickCount;
                    ++click
                )
                {
                    if (
                        !clickRole(
                            role,
                            true,
                            5,
                            0.5
                        )
                    )
                    {
                        log(
                            QString(
                                "   ❌ [HOME FLOW] Role '%1' gagal diklik."
                            )
                            .arg(role)
                        );

                        return false;
                    }

                    if (
                        click
                        <
                        clickCount - 1
                    )
                    {
                        if (
                            !sleepInterruptible(
                                0.2
                            )
                        )
                        {
                            return false;
                        }
                    }
                }

                if (
                    m_runtimeMode
                    ==
                    "RANK"
                    &&
                    role
                    ==
                    "start_search"
                )
                {
                    log(
                        "   [RANK] Menunggu Confirm Attack..."
                    );

                    if (
                        !clickRole(
                            "confirm_attack",
                            true,
                            8,
                            0.5
                        )
                    )
                    {
                        log(
                            "   ❌ [RANK] Confirm Attack Button gagal diklik."
                        );

                        return false;
                    }
                }

                continue;
            }

            if (
                parsed.action
                ==
                "CLICK_ASSET"
            )
            {
                if (assetId.isEmpty())
                {
                    log(
                        "   ❌ [HOME FLOW] CLICK_ASSET tidak punya asset."
                    );

                    return false;
                }

                const int clickCount =
                    std::max(
                        1,
                        static_cast<int>(
                            jsonNumber(
                                rawValue,
                                1.0
                            )
                        )
                    );

                for (
                    int click = 0;
                    click < clickCount;
                    ++click
                )
                {
                    const VisionMatch found =
                        detectAsset(
                            assetId,
                            "full"
                        );

                    if (!found.found)
                    {
                        log(
                            QString(
                                "   ⚠️ [HOME FLOW] Asset '%1' tidak ditemukan. Step dilewati, lanjut ke step berikutnya."
                            )
                            .arg(
                                m_snapshot
                                    .assetNames
                                    .value(
                                        assetId,
                                        assetId
                                    )
                            )
                        );

                        break;
                    }

                    adbClick(
                        found.x,
                        found.y
                    );

                    if (
                        click
                        <
                        clickCount - 1
                    )
                    {
                        if (
                            !sleepInterruptible(
                                0.2
                            )
                        )
                        {
                            return false;
                        }
                    }
                }

                continue;
            }

            if (
                parsed.action
                ==
                "WAIT_ROLE"
            )
            {
                if (role.isEmpty())
                {
                    log(
                        "   ❌ [HOME FLOW] WAIT_ROLE tidak punya role."
                    );

                    return false;
                }

                const double timeout =
                    jsonNumber(
                        rawValue,
                        10.0
                    );

                const VisionMatch found =
                    waitForRole(
                        role,
                        timeout
                    );

                if (!found.found)
                {
                    log(
                        QString(
                            "   ❌ [HOME FLOW] Timeout menunggu role '%1'."
                        )
                        .arg(role)
                    );

                    return false;
                }

                log(
                    QString(
                        "   👁️ [HOME FLOW] Role '%1' siap di (%2, %3)."
                    )
                    .arg(role)
                    .arg(found.x)
                    .arg(found.y)
                );

                continue;
            }

            if (
                parsed.action
                ==
                "WAIT_ASSET"
            )
            {
                if (assetId.isEmpty())
                {
                    log(
                        "   ❌ [HOME FLOW] WAIT_ASSET tidak punya asset."
                    );

                    return false;
                }

                const double timeout =
                    jsonNumber(
                        rawValue,
                        10.0
                    );

                const VisionMatch found =
                    waitForAsset(
                        assetId,
                        timeout
                    );

                if (!found.found)
                {
                    log(
                        QString(
                            "   ❌ [HOME FLOW] Timeout menunggu asset '%1'."
                        )
                        .arg(
                            m_snapshot
                                .assetNames
                                .value(
                                    assetId,
                                    assetId
                                )
                        )
                    );

                    return false;
                }

                continue;
            }

            if (
                parsed.action
                ==
                "ADB_BACK"
            )
            {
                const int count =
                    std::max(
                        1,
                        static_cast<int>(
                            jsonNumber(
                                rawValue,
                                1.0
                            )
                        )
                    );

                for (
                    int back = 0;
                    back < count;
                    ++back
                )
                {
                    adbBack();

                    if (
                        back
                        <
                        count - 1
                    )
                    {
                        if (
                            !sleepInterruptible(
                                0.3
                            )
                        )
                        {
                            return false;
                        }
                    }
                }

                continue;
            }

            log(
                QString(
                    "   ⚠️ [HOME FLOW] Action '%1' belum dikenal, dilewati."
                )
                .arg(
                    parsed.action
                )
            );
        }

        return !stopped();
    }

    bool runFindEnemyFlow()
    {
        const int kHomeFlowRetryLimit = 3;
        int attempt = 0;
        bool softRecoveryUsed = false;
        int coldRecoveries = 0;

        while (!stopped())
        {
            ++attempt;

            if (
                runFindEnemyFlowOnce()
            )
            {
                return true;
            }

            if (stopped())
                return false;

            const QString flowName =
                m_runtimeMode
                ==
                "RANK"
                ? "Flow Rank"
                : "Flow Biasa";

            log(
                QString(
                    attempt < kHomeFlowRetryLimit
                    ? "   ↻ [HOME FLOW] %1 gagal pada percobaan %2/3. Ulang dari STEP 1..."
                    : "   ⚠️ [HOME FLOW] %1 gagal pada percobaan %2/3. Batas retry tercapai; mencari tombol penyelamat..."
                )
                .arg(flowName)
                .arg(attempt)
            );

            if (attempt >= kHomeFlowRetryLimit)
            {
                const bool softRecovered =
                    checkAndRecover();

                if (
                    softRecovered
                    &&
                    !softRecoveryUsed
                )
                {
                    softRecoveryUsed = true;
                    attempt = 0;

                    log(
                        "   ↻ [HOME FLOW] Tombol penyelamat diklik. Counter retry direset sebelum mengulang flow."
                    );

                    if (!sleepInterruptible(0.75))
                        return false;

                    continue;
                }

                if (softRecovered)
                {
                    log(
                        "⚠️ [HOME FLOW] Tombol penyelamat sudah pernah dijalankan tetapi flow masih gagal. Lanjut hard recovery."
                    );
                }
                else
                {
                    const bool anchorVisible =
                        anyHomeFlowAnchorVisible();

                    log(
                        anchorVisible
                        ? "⚠️ [HOME FLOW] Ada anchor visual, tetapi tidak ada tombol penyelamat yang dapat diklik. Lanjut hard recovery."
                        : "⚠️ [HOME FLOW] Tidak ada anchor flow/recovery setelah 3 percobaan. Lanjut hard recovery."
                    );
                }

                if (!adbOnlineForAutoRestart())
                {
                    log(
                        "🛑 [HOME FLOW] ADB tidak online. Cold recovery CoC dibatalkan."
                    );
                    return false;
                }

                if (coldRecoveries >= 1)
                {
                    log(
                        "🛑 [HOME FLOW] Sudah 1x cold recovery tetapi flow tetap gagal setelah 3 percobaan. Serahkan ke auto-restart runtime."
                    );
                    return false;
                }

                ++coldRecoveries;

                if (
                    !coldRecoverCocToAttack(
                        QString(
                            "%1 gagal setelah 3 percobaan dan recovery tombol tidak menyelesaikan kondisi"
                        )
                        .arg(flowName)
                    )
                )
                {
                    log(
                        "[HOME FLOW] Cold recovery melewati batas tunggu Attack Button."
                    );
                    return false;
                }

                log(
                    "✅ [HOME FLOW] CoC pulih di layar Home. Counter retry direset; ulang flow dari STEP 1."
                );
                attempt = 0;
                softRecoveryUsed = false;
                continue;
            }

            if (
                !sleepInterruptible(
                    0.75
                )
            )
            {
                return false;
            }
        }

        return false;
    }
};
}

RuntimeEngine::RuntimeEngine(
    ProfileManager *profileManager,
    AssetLibrary *assetLibrary,
    QObject *parent
)
    : QObject(parent),
      m_profileManager(
          profileManager
      ),
      m_assetLibrary(
          assetLibrary
      )
{
    m_visionEngine =
        new VisionEngine(
            m_profileManager,
            m_assetLibrary,
            this
        );
}

RuntimeEngine::~RuntimeEngine()
{
    stop();

    if (m_thread)
    {
        QThread *thread =
            m_thread;

        thread->disconnect(this);

        if (!thread->wait(30000))
        {
            // Semua WAIT internal interruptible; ini hanya guard terakhir bila
            // sedang ada proses eksternal ADB/MEmu yang belum selesai timeout.
            thread->wait();
        }

        m_thread =
            nullptr;

        delete thread;
    }
}

void RuntimeEngine::setLaunchProfileData(
    const ConfigData &config,
    const DashboardData &dashboard,
    const LineupData &lineup,
    const QString &profileName
)
{
    m_launchProfileName = profileName;
    m_launchConfig = config;
    m_launchDashboard = dashboard;
    m_launchLineup = lineup;
    m_hasLaunchProfileData = true;
}

bool RuntimeEngine::isRunning() const
{
    return m_running.load();
}

void RuntimeEngine::startNavigation()
{
    if (
        m_running.exchange(
            true
        )
    )
    {
        emit logMessage(
            "⚠️ Runtime sudah berjalan."
        );

        return;
    }

    if (
        !m_profileManager
        ||
        !m_assetLibrary
        ||
        !m_visionEngine
    )
    {
        m_running.store(
            false
        );

        emit runningChanged(false);
        emit statusChanged(
            "STOPPED"
        );

        emit logMessage(
            "❌ Runtime dependency belum siap."
        );

        return;
    }

    m_assetLibrary
        ->reload();

    RuntimeSnapshot snapshot;
    snapshot.profileName = m_hasLaunchProfileData && !m_launchProfileName.isEmpty()
        ? m_launchProfileName : m_profileManager->activeProfile();
    snapshot.wallFlow = WallFlowStore::load(m_assetLibrary->globalPath("wall_flow.json"), &snapshot.wallFlowError);

    // v24: ambil state dari window/proses yang menekan START. Ini penting
    // ketika beberapa Melati.exe memakai data/profiles.json yang sama.
    if (m_hasLaunchProfileData)
    {
        snapshot.config = m_launchConfig;
        snapshot.dashboard = m_launchDashboard;
        snapshot.lineup = m_launchLineup;
    }
    else
    {
        snapshot.config = m_profileManager->loadConfig();
        snapshot.dashboard = m_profileManager->loadDashboard();
        snapshot.lineup = m_profileManager->loadLineup();
    }

    snapshot.normalFlow =
        loadSteps(
            m_assetLibrary
                ->globalPath(
                    "find_enemy_flow.json"
                )
        );

    snapshot.rankFlow =
        loadSteps(
            m_assetLibrary
                ->globalPath(
                    "rank_enemy_flow.json"
                )
        );

    snapshot.recoveryButtons =
        RecoveryButtonStore::buttons(
            RecoveryButtonStore::load(
                m_assetLibrary
                    ->globalPath(
                        "recovery_buttons.json"
                    )
            )
        );

    snapshot.customFlowRoot =
        CustomFlowStore::load(
            m_assetLibrary->globalPath(
                "custom_flows.json"
            )
        );

    if (snapshot.normalFlow.isEmpty())
        snapshot.normalFlow =
            defaultNormalFlow();

    if (snapshot.rankFlow.isEmpty())
        snapshot.rankFlow =
            defaultRankFlow();

    for (
        const VisualAsset &asset :
            m_assetLibrary
                ->assets()
    )
    {
        snapshot.assetNames[
            asset.id
        ] =
            asset.name;

        const QString role =
            asset.role
                .trimmed()
                .toLower();

        if (
            !role.isEmpty()
            &&
            asset.enabled
        )
        {
            snapshot
                .roleAssets[
                    role
                ]
                .append(
                    asset.id
                );
        }
    }

    m_stopRequested.store(
        false
    );

    emit runningChanged(true);
    emit statusChanged(
        "STARTING"
    );

    m_thread =
        QThread::create(
            [
                this,
                snapshot
            ]()
            {
                // Worker-local QObject graph. Tidak ada Vision/Profile/Asset QObject
                // milik UI thread yang dipanggil dari worker.
                ProfileManager workerProfile;
                workerProfile.setSessionOverride(
                    snapshot.config,
                    snapshot.dashboard,
                    snapshot.lineup
                );

                AssetLibrary workerAssets;

                workerAssets.reload();

                VisionEngine workerVision(
                    &workerProfile,
                    &workerAssets
                );

                OcrEngine workerOcr(
                    &workerProfile,
                    &workerAssets,
                    &workerVision
                );
                workerOcr.setStopCheck([this](){ return m_stopRequested.load(); });

                BattleEngine workerBattle(
                    &workerProfile,
                    &workerAssets,
                    &workerVision,
                    &m_stopRequested,
                    [this](
                        const QString &message
                    )
                    {
                        emit logMessage(
                            message
                        );
                    },
                    [this](
                        const QString &value
                    )
                    {
                        emit statusChanged(
                            value
                        );
                    },
                    [this]() { emit battleStarted(); },
                    [this]() { emit recoveryAction(); }
                );

                RuntimeWorker worker(
                    this,
                    &workerVision,
                    &workerOcr,
                    &workerBattle,
                    snapshot,
                    &m_stopRequested,
                    &workerAssets
                );

                QString message;

                const bool success =
                    worker.runWithAutoRestart(
                        &message
                    );

                emit navigationFinished(
                    success,
                    message
                );
            }
        );

    connect(
        m_thread,
        &QThread::finished,
        this,
        [this]()
        {
            QThread *finishedThread =
                m_thread;

            m_thread =
                nullptr;

            m_running.store(
                false
            );

            emit runningChanged(false);

            if (
                finishedThread
            )
            {
                finishedThread
                    ->deleteLater();
            }
        }
    );

    m_thread->start();
}

void RuntimeEngine::startCustomFlow(const QString &flowId)
{
    const QString requestedFlowId = flowId.trimmed();
    if (requestedFlowId.isEmpty()) {
        emit logMessage("❌ Custom Flow ID kosong.");
        return;
    }

    if (m_running.exchange(true)) {
        emit logMessage("⚠️ Runtime lain sedang berjalan. Custom Flow dibatalkan.");
        return;
    }

    if (!m_profileManager || !m_assetLibrary || !m_visionEngine) {
        m_running.store(false);
        emit runningChanged(false);
        emit statusChanged("STOPPED");
        emit logMessage("❌ Runtime dependency belum siap.");
        return;
    }

    m_assetLibrary->reload();
    RuntimeSnapshot snapshot;
    snapshot.profileName = m_hasLaunchProfileData && !m_launchProfileName.isEmpty()
        ? m_launchProfileName : m_profileManager->activeProfile();
    snapshot.wallFlow = WallFlowStore::load(m_assetLibrary->globalPath("wall_flow.json"), &snapshot.wallFlowError);
    if (m_hasLaunchProfileData) {
        snapshot.config = m_launchConfig;
        snapshot.dashboard = m_launchDashboard;
        snapshot.lineup = m_launchLineup;
    } else {
        snapshot.config = m_profileManager->loadConfig();
        snapshot.dashboard = m_profileManager->loadDashboard();
        snapshot.lineup = m_profileManager->loadLineup();
    }

    snapshot.normalFlow = loadSteps(m_assetLibrary->globalPath("find_enemy_flow.json"));
    snapshot.rankFlow = loadSteps(m_assetLibrary->globalPath("rank_enemy_flow.json"));
    snapshot.recoveryButtons = RecoveryButtonStore::buttons(
        RecoveryButtonStore::load(
            m_assetLibrary->globalPath("recovery_buttons.json")
        )
    );
    if (snapshot.normalFlow.isEmpty()) snapshot.normalFlow = defaultNormalFlow();
    if (snapshot.rankFlow.isEmpty()) snapshot.rankFlow = defaultRankFlow();
    snapshot.customFlowRoot = CustomFlowStore::load(m_assetLibrary->globalPath("custom_flows.json"));

    if (CustomFlowStore::flowById(snapshot.customFlowRoot, requestedFlowId).isEmpty()) {
        m_running.store(false);
        emit runningChanged(false);
        emit statusChanged("STOPPED");
        emit logMessage(QString("❌ Custom Flow '%1' tidak ditemukan.").arg(requestedFlowId));
        return;
    }

    for (const VisualAsset &asset : m_assetLibrary->assets()) {
        snapshot.assetNames[asset.id] = asset.name;
        const QString role = asset.role.trimmed().toLower();
        if (!role.isEmpty() && asset.enabled)
            snapshot.roleAssets[role].append(asset.id);
    }

    m_stopRequested.store(false);
    emit runningChanged(true);
    emit statusChanged("CUSTOM FLOW");

    m_thread = QThread::create([this, snapshot, requestedFlowId]() {
        ProfileManager workerProfile;
        workerProfile.setSessionOverride(snapshot.config, snapshot.dashboard, snapshot.lineup);
        AssetLibrary workerAssets;
        workerAssets.reload();
        VisionEngine workerVision(&workerProfile, &workerAssets);
        OcrEngine workerOcr(&workerProfile, &workerAssets, &workerVision);
        workerOcr.setStopCheck([this](){ return m_stopRequested.load(); });
        BattleEngine workerBattle(
            &workerProfile,
            &workerAssets,
            &workerVision,
            &m_stopRequested,
            [this](const QString &message) { emit logMessage(message); },
            [this](const QString &value) { emit statusChanged(value); },
            [this]() { emit battleStarted(); },
            [this]() { emit recoveryAction(); });

        RuntimeWorker worker(this, &workerVision, &workerOcr, &workerBattle, snapshot, &m_stopRequested, &workerAssets);
        QString message;
        const bool success = worker.runCustomFlowOnlyWithAutoRestart(requestedFlowId, &message);
        emit navigationFinished(success, message);
    });

    connect(m_thread, &QThread::finished, this, [this]() {
        QThread *finishedThread = m_thread;
        m_thread = nullptr;
        m_running.store(false);
        emit runningChanged(false);
        if (finishedThread) finishedThread->deleteLater();
    });
    m_thread->start();
}

void RuntimeEngine::startSingleAttack()
{
    if (
        m_running.exchange(
            true
        )
    )
    {
        emit logMessage(
            "⚠️ Bot sedang berjalan. ATTACK NOW dibatalkan."
        );

        return;
    }

    if (
        !m_profileManager
        ||
        !m_assetLibrary
        ||
        !m_visionEngine
    )
    {
        m_running.store(false);
        emit runningChanged(false);
        emit statusChanged("STOPPED");
        emit logMessage("❌ Runtime dependency belum siap.");
        return;
    }

    m_assetLibrary->reload();
    m_stopRequested.store(false);

    const ConfigData launchConfig = m_hasLaunchProfileData
        ? m_launchConfig
        : m_profileManager->loadConfig();
    const DashboardData launchDashboard = m_hasLaunchProfileData
        ? m_launchDashboard
        : m_profileManager->loadDashboard();
    const LineupData launchLineup = m_hasLaunchProfileData
        ? m_launchLineup
        : m_profileManager->loadLineup();

    emit runningChanged(true);
    emit statusChanged("MANUAL ATTACK");
    emit logMessage("🚀 Melati - Manual Attack");
    emit logMessage(
        QString("   [INSTANCE] PID=%1 | ADB=127.0.0.1:%2")
            .arg(QCoreApplication::applicationPid())
            .arg(launchConfig.port)
    );
    emit logMessage("   ATTACK NOW: langsung menjalankan satu siklus battle pada layar saat ini.");

    m_thread =
        QThread::create(
            [this, launchConfig, launchDashboard, launchLineup]()
            {
                ProfileManager workerProfile;
                workerProfile.setSessionOverride(
                    launchConfig,
                    launchDashboard,
                    launchLineup
                );

                AssetLibrary workerAssets;
                workerAssets.reload();

                VisionEngine workerVision(
                    &workerProfile,
                    &workerAssets
                );

                BattleEngine workerBattle(
                    &workerProfile,
                    &workerAssets,
                    &workerVision,
                    &m_stopRequested,
                    [this](const QString &message)
                    {
                        emit logMessage(message);
                    },
                    [this](const QString &value)
                    {
                        emit statusChanged(value);
                    },
                    [this]() { emit battleStarted(); },
                    [this]() { emit recoveryAction(); }
                );

                const bool success =
                    workerBattle.runBattle(
                        launchDashboard.mode.trimmed().toUpper()
                        ==
                        "RANK"
                    );

                QString message;

                if (m_stopRequested.load())
                {
                    message = "Manual attack dihentikan user.";
                    emit logMessage("🛑 Manual Attack dihentikan.");
                }
                else if (success)
                {
                    message = "Manual attack selesai.";
                    emit logMessage("🛑 Manual Attack selesai. Bot berhenti.");
                }
                else
                {
                    message = "Manual attack selesai dengan warning.";
                    emit logMessage("⚠️ Manual Attack selesai dengan warning.");
                }

                emit statusChanged("STOPPED");
                emit navigationFinished(success, message);
            }
        );

    connect(
        m_thread,
        &QThread::finished,
        this,
        [this]()
        {
            QThread *finishedThread = m_thread;
            m_thread = nullptr;
            m_running.store(false);
            emit runningChanged(false);

            if (finishedThread)
                finishedThread->deleteLater();
        }
    );

    m_thread->start();
}

void RuntimeEngine::stop()
{
    if (!m_running.load())
        return;

    m_stopRequested.store(
        true
    );

    emit statusChanged(
        "STOPPING"
    );

    emit logMessage(
        "🛑 STOP diminta. Menunggu step runtime berhenti..."
    );
}
