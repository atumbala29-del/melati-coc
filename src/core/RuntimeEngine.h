#pragma once

#include <QObject>
#include <QString>

#include <atomic>

#include "ProfileManager.h"

class AssetLibrary;
class QThread;
class VisionEngine;

class RuntimeEngine : public QObject
{
    Q_OBJECT

public:
    explicit RuntimeEngine(
        ProfileManager *profileManager,
        AssetLibrary *assetLibrary,
        QObject *parent = nullptr
    );

    ~RuntimeEngine() override;

    bool isRunning() const;

    // v24: snapshot konfigurasi dari WINDOW yang menekan START/ATTACK NOW.
    // Tidak membaca ulang active_profile global ketika worker sudah berjalan.
    void setLaunchProfileData(
        const ConfigData &config,
        const DashboardData &dashboard,
        const LineupData &lineup,
        const QString &profileName = QString()
    );

public slots:
    void startNavigation();
    void startSingleAttack();
    void startCustomFlow(const QString &flowId);
    void stop();

signals:
    void battleStarted();
    void recoveryAction();
    void wallsUpgraded(const QString &profileName, int selectedWallCount);
    void logMessage(
        const QString &message
    );

    void statusChanged(
        const QString &status
    );

    void runningChanged(
        bool running
    );

    void navigationFinished(
        bool success,
        const QString &message
    );

private:
    ProfileManager *m_profileManager =
        nullptr;

    AssetLibrary *m_assetLibrary =
        nullptr;

    VisionEngine *m_visionEngine =
        nullptr;

    QThread *m_thread =
        nullptr;

    std::atomic_bool m_stopRequested{
        false
    };

    std::atomic_bool m_running{
        false
    };

    QString m_launchProfileName;
    bool m_hasLaunchProfileData = false;
    ConfigData m_launchConfig;
    DashboardData m_launchDashboard;
    LineupData m_launchLineup;
};
