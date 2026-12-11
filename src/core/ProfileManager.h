#pragma once

#include <QObject>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

struct ConfigData
{
    QString adbPath = R"(C:\Program Files\Microvirt\MEmu\adb.exe)";
    int port = 21503;
    QString resolution = "1920x1080";
    int minLootGold = 1000000;
    int minLootElixir = 1000000;
    int minUpgradeGold = 10000000;
    int minUpgradeElixir = 10000000;
    int extraClick = 0;
    int surrenderTime = 90;
    QJsonObject automation;
};

struct DashboardData
{
    QString mode = "UPGRADE + FARM";
    QString rankCompletedNextMode = "FARM ONLY";
    QString spellDropMode = "BASE_CENTER";
    bool eventAfterReturnHome = false;
    bool upgradeWall = true;
    bool upgradeBuilding = false;
    bool upgradeHero = false;
    bool upgradeTroops = false;
};

struct LineupItem
{
    QString assetId;
    QString category;
    QString type = "TROOP";
    int qty = 1;

    // v22: 0 = ikuti HERO_SKILL di Attack Flow / legacy timer.
    // >0 = aktifkan skill hero otomatis setelah total spell sebanyak nilai ini dijatuhkan.
    int heroSkillAfterSpells = 0;
    // Per hero, total skill taps and delay between taps (not after the final tap).
    int heroSkillClicks = 1;
    double heroSkillDelaySeconds = 0.5;

    // v32: jeda antar cast untuk row SPELL ini.
    // Row SPELL baru default 0.5s. Profile lama tanpa field ini dimigrasikan
    // ke 3.0s agar perilaku legacy sebelumnya tidak berubah diam-diam.
    double spellDelaySeconds = 0.5;
};

using LineupData = QList<LineupItem>;

class ProfileManager : public QObject
{
    Q_OBJECT

public:
    explicit ProfileManager(QObject *parent = nullptr);

    QString storagePath() const;
    QString activeProfile() const;
    QStringList profileNames() const;

    bool setActiveProfile(const QString &name);
    bool deleteProfile(const QString &name);

    ConfigData loadConfig(const QString &profileName = QString()) const;
    DashboardData loadDashboard(const QString &profileName = QString()) const;
    LineupData loadLineup(const QString &profileName = QString()) const;

    // All Tools -> Automation settings are shared by every profile.
    // Dashboard/Settings/Lineup remain profile-specific.
    QJsonObject loadToolsAutomation() const;
    bool saveToolsAutomation(const QJsonObject &automation);

    bool saveConfig(const ConfigData &config);
    bool saveDashboard(const DashboardData &dashboard);
    bool saveLineup(const LineupData &lineup);

    bool saveProfile(
        const QString &name,
        const ConfigData &config,
        const DashboardData &dashboard,
        const LineupData &lineup
    );

    // v24: worker runtime memakai snapshot milik window/proses yang menekan START.
    // Ini mencegah instance lain yang mengganti active_profile/port ikut mengubah
    // target ADB pada runtime yang sedang berjalan.
    void setSessionOverride(
        const ConfigData &config,
        const DashboardData &dashboard,
        const LineupData &lineup
    );
    void clearSessionOverride();

signals:
    void activeProfileChanged(const QString &name);
    // Section is config/dashboard/lineup/all, so one successful autosave cannot
    // hide an earlier failure in a different section.
    void profileSaveFinished(const QString &name, const QString &section, bool success);

private:
    QString m_storagePath;
    QString m_activeProfile = "Default";

    bool m_sessionOverrideEnabled = false;
    ConfigData m_sessionConfig;
    DashboardData m_sessionDashboard;
    LineupData m_sessionLineup;

    QJsonObject readRoot() const;
    bool writeRoot(const QJsonObject &root) const;
};
