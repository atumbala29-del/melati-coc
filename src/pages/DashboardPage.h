#pragma once

#include "../core/ProfileManager.h"

#include <QWidget>
#include <QElapsedTimer>
#include <QHash>

class ProfileManager;
class AssetLibrary;
class QVBoxLayout;
class QGridLayout;
class QLabel;
class QPushButton;
class ToggleSwitch;
class QTimer;

class DashboardPage : public QWidget
{
    Q_OBJECT

public:
    explicit DashboardPage(ProfileManager *profileManager, AssetLibrary *assetLibrary, QWidget *parent = nullptr);

    DashboardData currentData() const;
    void setData(const DashboardData &dashboard);
    void reloadFromProfile();
    void applyAppearance(bool orbit);
    void fitCommand(int scale);
    void setProfileContext(const QString &name, const ConfigData &config);
    void setRememberWindowPositionEnabled(bool enabled);
    bool rememberWindowPositionEnabled() const;

public slots:
    void refreshSpellDropMode();
    void refreshCustomFlows();
    void refreshBattlePopupWatcher();
    void setRuntimeRunning(
        bool running
    );
    void recordBattleStarted();
    void recordRecoveryAction();
    void recordWallsUpgraded(const QString &profileName, int count);
    void setLicenseState(
        bool active,
        bool lifetime,
        qint64 remainingSeconds,
        const QString &expiresAt,
        const QString &status,
        const QString &deviceId,
        const QString &lastVerifiedAt
    );

signals:
    void wallCounterMessage(const QString &message);
    void startRuntimeRequested();
    void attackNowRequested();
    void stopRuntimeRequested();
    void customFlowRequested(const QString &flowId);
    void rememberWindowPositionChanged(bool enabled);

private:
    class CommandView;
    CommandView *m_commandView = nullptr;
    QWidget *m_standardView = nullptr;
    QWidget *m_commandUpgrade = nullptr;
    void setupCommandView(QVBoxLayout *surface);
    void showCommandView(bool active);
    void updateRankState();
    void saveToProfile();
    void saveSpellDropMode();
    void saveBattlePopupWatcher();
    void refreshSessionSummary();
    void loadWallTotal();
    bool saveWallTotal(const QString &profileName);
    void flushPendingWallTotals();

    ProfileManager *m_profileManager = nullptr;
    AssetLibrary *m_assetLibrary = nullptr;
    bool m_loading = false;
    bool m_loadingSpellMode = false;
    bool m_runtimeRunning = false;
    QElapsedTimer m_sessionClock;
    QTimer *m_sessionTimer = nullptr;
    qint64 m_sessionElapsedMs = 0;
    quint64 m_sessionAttacks = 0;
    quint64 m_sessionRecoveries = 0;
    quint64 m_sessionWalls = 0;
    quint64 m_totalWalls = 0;
    QHash<QString, quint64> m_pendingWallDeltas;
    QTimer *m_wallSaveRetryTimer = nullptr;
    QString m_lastWallSaveError;
    QString m_sessionProfile;
    QLabel *m_sessionTitle = nullptr;
    QLabel *m_sessionDuration = nullptr;
    QLabel *m_sessionAttackCount = nullptr;
    QLabel *m_sessionRecoveryCount = nullptr;
    QLabel *m_sessionWallCount = nullptr;

    // Dashboard 2.0 presentation state; config still comes from DashboardData.
    QWidget *m_controlCard = nullptr;
    QWidget *m_modeCard = nullptr;
    QWidget *m_advancedCard = nullptr;
    QWidget *m_upgradeCard = nullptr;
    QWidget *m_rankSettingsCard = nullptr;
    QWidget *m_advancedPanel = nullptr;
    QPushButton *m_advancedButton = nullptr;
    QLabel *m_upgradeContextHint = nullptr;
    QLabel *m_modeInfo = nullptr;

    QPushButton *m_btnUpgradeFarm = nullptr;
    QPushButton *m_btnFarmOnly = nullptr;
    QPushButton *m_btnRank = nullptr;

    QPushButton *m_btnAfterFarm = nullptr;
    QPushButton *m_btnAfterUpgrade = nullptr;

    QPushButton *m_btnSpellBaseCenter = nullptr;
    QPushButton *m_btnSpellCustomPoints = nullptr;
    QLabel *m_spellResolutionHint = nullptr;

    ToggleSwitch *m_wallEnabled = nullptr;
    ToggleSwitch *m_buildingEnabled = nullptr;
    ToggleSwitch *m_heroEnabled = nullptr;
    ToggleSwitch *m_troopsEnabled = nullptr;
    ToggleSwitch *m_eventToggle = nullptr;
    ToggleSwitch *m_battlePopupToggle = nullptr;
    ToggleSwitch *m_rememberWindowToggle = nullptr;

    QPushButton *m_btnRuntimeStart = nullptr;
    QPushButton *m_btnRuntimeStop = nullptr;
    QPushButton *m_btnRuntimeAttack = nullptr;
    QLabel *m_runtimeStateBadge = nullptr;
    QLabel *m_runtimeContextLabel = nullptr;
    QLabel *m_profileBadge = nullptr;
    QLabel *m_targetLabel = nullptr;
    QLabel *m_resolutionLabel = nullptr;
    QGridLayout *m_customFlowGrid = nullptr;
    QWidget *m_customFlowCard = nullptr;

    QLabel *m_licenseStatusLabel = nullptr;
    QLabel *m_licenseRemainingLabel = nullptr;
    QLabel *m_licenseExpiryLabel = nullptr;
    QLabel *m_licenseDeviceLabel = nullptr;
    QLabel *m_licenseVerifiedLabel = nullptr;
};
