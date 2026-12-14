#pragma once

#include <QHash>
#include <QByteArray>
#include <QElapsedTimer>
#include <QImage>
#include <QJsonArray>
#include <QJsonObject>
#include <QPoint>
#include <QSet>
#include <QSize>
#include <QString>
#include <QStringList>
#include <QVector>

#include <atomic>
#include <functional>

class AssetLibrary;
class ProfileManager;
class VisionEngine;
struct LineupItem;
struct VisionMatch;

class BattleEngine
{
public:
    using MessageCallback = std::function<void(const QString &)>;
    using EventCallback = std::function<void()>;

    BattleEngine(
        ProfileManager *profileManager,
        AssetLibrary *assetLibrary,
        VisionEngine *visionEngine,
        std::atomic_bool *stopRequested,
        MessageCallback logger,
        MessageCallback status,
        EventCallback battleStarted = {},
        EventCallback recoveryAction = {}
    );

    bool runBattle(bool rankMode = false);
    static QJsonArray defaultAttackFlow();

private:
#ifdef MELATI_TEST_SOURCE_DIR
    friend struct HeroSkillTimingFixture;
#endif
    ProfileManager *m_profileManager = nullptr;
    AssetLibrary *m_assetLibrary = nullptr;
    VisionEngine *m_visionEngine = nullptr;
    std::atomic_bool *m_stopRequested = nullptr;
    MessageCallback m_log;
    MessageCallback m_status;
    EventCallback m_battleStarted;
    EventCallback m_recoveryAction;

    QString m_side;
    QVector<QPoint> m_attackPoints;
    QVector<QPoint> m_deployBag;
    QPoint m_lastDeployPoint;
    bool m_hasLastDeployPoint = false;
    int m_spellPointIndex = 0;
    QString m_spellPointSide;
    QHash<int, QPoint> m_lineupPositions;
    qint64 m_firstDropMs = 0;
    bool m_battleRunning = false;
    qint64 m_legacySequenceStartMs = 0;

    // v30: Rank battle tidak memakai surrender timer. Setelah 120s, cek Forward Button.
    bool m_rankMode = false;
    bool m_rankForwardClicked = false;
    bool m_rankForwardMissingLogged = false;

    // v28: cooperative random-popup watcher selama battle.
    bool m_battlePopupEnabled = false;
    bool m_handlingBattlePopup = false;
    QJsonArray m_battlePopupWatchers;
    QHash<QString, qint64> m_battlePopupLastClickMs;
    QElapsedTimer m_battlePopupClock;
    qint64 m_battlePopupNextScanMs = 0;
    qint64 m_battlePopupIntervalMs = 2000;

    // v22: global spell counter untuk trigger skill hero di tengah row spell.
    int m_spellDropCount = 0;
    QSet<QString> m_heroSkillsActivated;

    // Owned by this battle worker. Repeats are dispatched only between
    // gestures, never by a second thread that could change the selected slot.
    struct HeroSkillSequence {
        QString id;
        QString reason;
        QPoint slot;
        int total;
        qint64 intervalMs;
        int sent = 0;
        qint64 nextMs = 0;
    };
    QElapsedTimer m_heroSkillClock;
    QVector<HeroSkillSequence> m_pendingHeroSkills;

    double policy(const char *key) const;
    bool stopped() const;
    bool sleepInterruptible(double seconds) const;
    void log(const QString &message) const;
    void status(const QString &message) const;

    QString adbPath() const;
    QString adbDevice() const;
    bool process(const QString &program, const QStringList &arguments, int timeoutMs,
                 QByteArray *stdoutData = nullptr, int *exitCode = nullptr) const;
    bool adbCommand(const QStringList &command, int timeoutMs = 10000) const;
    bool adbClick(int x, int y) const;
    bool adbSwipePress(int x, int y, int duration = 100) const;
    bool adbAtomicSelectAndDrop(int slotX, int slotY, int dropX, int dropY) const;
    bool adbExecuteChain(const QStringList &commands) const;
    bool adbScrollStep(const QJsonObject &step) const;
    QString findMemucExecutable() const;
    int memuVmIndex(const QString &memuc) const;
    bool zoomOutFlow(int steps = 6) const;

    QString foregroundPackage() const;
    bool bringCocToForeground();
    bool recoverCocForegroundIfNeeded();

    VisionMatch detectRole(const QString &role) const;
    VisionMatch detectRoleOnImage(const QString &role, const QImage &screen) const;
    bool clickRole(const QString &role, bool required, int retries, double delay);

    QJsonArray attackFlow() const;
    QJsonObject geometryPreset() const;
    QVector<QPoint> slotPositions() const;
    QSize runtimeResolutionSize() const;
    QPoint scaleBasePoint(int x, int y) const;
    QPoint scaledStoredPoint(const QJsonArray &point, const QString &sourceResolution) const;
    QJsonObject sideGeometry() const;
    QVector<QPoint> generateAttackPoints(const QString &side) const;
    QPoint activeBaseCenter() const;
    QVector<QPoint> activeSpellPoints() const;
    QPoint nextSpellPoint(bool *ok = nullptr);
    QPoint attackCentroid() const;
    QPoint randomDeployPoint();
    void initializeAttack();

    QString lineupType(const LineupItem &item) const;
    int findLineupIndexByAsset(const QString &assetId) const;
    QPoint fallbackSlotPosition(int index) const;
    QPoint resolveLineupPosition(int index, bool force = false, bool *ok = nullptr);
    int refreshLineupDetection();

    int jitter(int spread) const;
    bool testDropValid(int x, int y);
    bool deployMassiveCombinedWave();
    QPoint flowTargetPoint(const QString &targetMode);
    bool deployFlowSpell(int index, int count);
    double spellDelayForRow(int index) const;
    bool deployFlowItem(const QString &assetId, int count, const QString &targetMode, int spread = 25);

    void resetHeroSkillTriggers();
    bool tapHeroSkill(HeroSkillSequence &skill);
    bool dispatchHeroRepeats();
    void noteSpellDropped();
    bool activateHeroNow(const QString &assetId, const QString &reason);
    bool activateFlowHero(const QString &assetId);

    bool clickFlowAsset(const QString &assetId);

    void loadBattlePopupConfig();
    bool handleBattlePopups();
    bool battleSleepInterruptible(double seconds);

    bool surrenderBattle();
    bool handleRankForwardAfter120(qint64 nowMs, qint64 battleStartMs);
    void monitorDynamicBattle();
    void runEventAfterReturnHome();
    bool returnHomeAfterBattle(double initialDelay);
    bool runDynamicAttack(const QJsonArray &flow);
    bool deploySpellPacedAtomic(int index, int count);
    bool beginLegacyWavePhase();
    bool runLegacyBattleLoopPhase();
    bool runLegacyAttack();
};
