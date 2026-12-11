#include "ProfileManager.h"
#include "AutomationConfig.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QLockFile>
#include <QSaveFile>

namespace
{
QJsonObject configToJson(const ConfigData &config)
{
    QJsonObject json;
    json["adb_path"] = config.adbPath;
    json["port"] = config.port;
    json["resolution"] = config.resolution;
    json["min_loot_gold"] = config.minLootGold;
    json["min_loot_elixir"] = config.minLootElixir;
    json["min_up_gold"] = config.minUpgradeGold;
    json["min_up_elixir"] = config.minUpgradeElixir;
    json["extra_click"] = config.extraClick;
    json["surrender_time"] = config.surrenderTime;
    json["automation"] = AutomationConfig::normalized(config.automation);
    return json;
}

ConfigData configFromJson(const QJsonObject &json)
{
    ConfigData config;
    config.adbPath = json.value("adb_path").toString(config.adbPath);
    config.port = json.value("port").toInt(config.port);
    config.resolution = json.value("resolution").toString(config.resolution);
    config.minLootGold = json.value("min_loot_gold").toInt(config.minLootGold);
    config.minLootElixir = json.value("min_loot_elixir").toInt(config.minLootElixir);
    config.minUpgradeGold = json.value("min_up_gold").toInt(config.minUpgradeGold);
    config.minUpgradeElixir = json.value("min_up_elixir").toInt(config.minUpgradeElixir);
    config.extraClick = json.value("extra_click").toInt(config.extraClick);
    config.surrenderTime = json.value("surrender_time").toInt(config.surrenderTime);
    config.automation = AutomationConfig::normalized(json.value("automation").toObject());
    return config;
}

QJsonObject dashboardToJson(const DashboardData &dashboard)
{
    QJsonObject json;
    json["mode"] = dashboard.mode;
    json["rank_completed_next_mode"] = dashboard.rankCompletedNextMode;
    json["spell_drop_mode"] = dashboard.spellDropMode;
    json["event_after_return_home"] = dashboard.eventAfterReturnHome;
    json["upgrade_wall"] = dashboard.upgradeWall;
    json["upgrade_building"] = dashboard.upgradeBuilding;
    json["upgrade_hero"] = dashboard.upgradeHero;
    json["upgrade_troops"] = dashboard.upgradeTroops;
    return json;
}

DashboardData dashboardFromJson(const QJsonObject &json)
{
    DashboardData dashboard;

    QString mode =
        json.value("mode")
            .toString(dashboard.mode)
            .trimmed()
            .toUpper();

    if (
        mode != "UPGRADE + FARM"
        && mode != "FARM ONLY"
        && mode != "RANK"
    )
    {
        mode = "UPGRADE + FARM";
    }

    dashboard.mode = mode;

    QString rankNext =
        json.value("rank_completed_next_mode")
            .toString(dashboard.rankCompletedNextMode)
            .trimmed()
            .toUpper();

    if (
        rankNext != "FARM ONLY"
        && rankNext != "UPGRADE + FARM"
    )
    {
        rankNext = "FARM ONLY";
    }

    dashboard.rankCompletedNextMode = rankNext;

    QString spellDropMode =
        json.value("spell_drop_mode")
            .toString(dashboard.spellDropMode)
            .trimmed()
            .toUpper();

    if (
        spellDropMode != "BASE_CENTER"
        && spellDropMode != "CUSTOM_POINTS"
    )
    {
        spellDropMode = "BASE_CENTER";
    }

    dashboard.spellDropMode = spellDropMode;

    dashboard.eventAfterReturnHome =
        json.value("event_after_return_home")
            .toBool(dashboard.eventAfterReturnHome);

    // Legacy upgrade_more_wall setting is intentionally ignored: Wall always uses Upgrade More.

    dashboard.upgradeWall = json.value("upgrade_wall").toBool(true);
    dashboard.upgradeBuilding = json.value("upgrade_building").toBool(false);
    dashboard.upgradeHero = json.value("upgrade_hero").toBool(false);
    dashboard.upgradeTroops = json.value("upgrade_troops").toBool(false);
    return dashboard;
}

QJsonArray lineupToJson(const LineupData &lineup)
{
    QJsonArray array;

    for (const LineupItem &item : lineup)
    {
        QJsonObject json;
        json["asset_id"] = item.assetId;
        json["category"] = item.category;
        json["type"] = item.type;
        json["qty"] = qMax(1, item.qty);
        json["hero_skill_after_spells"] = qMax(0, item.heroSkillAfterSpells);
        json["hero_skill_clicks"] = qBound(1, item.heroSkillClicks, 10);
        json["hero_skill_delay_seconds"] = qBound(0.0, item.heroSkillDelaySeconds, 10.0);
        json["spell_delay_seconds"] =
            qBound(0.0, item.spellDelaySeconds, 10.0);
        array.append(json);
    }

    return array;
}

LineupData lineupFromJson(const QJsonArray &array)
{
    LineupData lineup;

    for (const QJsonValue &value : array)
    {
        if (!value.isObject())
            continue;

        const QJsonObject json = value.toObject();

        LineupItem item;
        item.assetId = json.value("asset_id").toString().trimmed();
        item.category = json.value("category").toString().trimmed();

        QString type =
            json.value("type")
                .toString("TROOP")
                .trimmed()
                .toUpper();

        if (
            type != "TROOP"
            && type != "HERO"
            && type != "SPELL"
        )
        {
            type = "TROOP";
        }

        item.type = type;
        item.qty = qMax(1, json.value("qty").toInt(1));
        item.heroSkillAfterSpells =
            qMax(0, json.value("hero_skill_after_spells").toInt(0));
        item.heroSkillClicks = qBound(1, json.value("hero_skill_clicks").toInt(1), 10);
        item.heroSkillDelaySeconds = qBound(0.0, json.value("hero_skill_delay_seconds").toDouble(0.5), 10.0);

        // v32: profile lama tanpa field ini tetap mewarisi tempo legacy 3.0s.
        const double loadedSpellDelay =
            json.contains("spell_delay_seconds")
                ? json.value("spell_delay_seconds").toDouble(0.5)
                : 3.0;

        item.spellDelaySeconds =
            qBound(0.0, loadedSpellDelay, 10.0);

        lineup.append(item);
    }

    return lineup;
}

QJsonObject makeDefaultProfile()
{
    QJsonObject profile;
    profile["config"] = configToJson(ConfigData{});
    profile["dashboard"] = dashboardToJson(DashboardData{});
    profile["lineup"] = QJsonArray();
    return profile;
}

// A single shared Tools policy replaces per-profile automation.
// Existing files seed this field once from their last-saved active profile.
QJsonObject initialGlobalAutomation(const QJsonObject &root)
{
    const QJsonObject profiles = root.value("profiles").toObject();
    const QString active = root.value("active_profile").toString("Default");
    QJsonObject profile = profiles.value(active).toObject();
    if (profile.isEmpty())
        profile = profiles.value("Default").toObject();
    const QJsonObject legacy = profile.value("config").toObject().value("automation").toObject();
    return AutomationConfig::normalized(legacy);
}

QJsonObject makeDefaultRoot()
{
    QJsonObject profiles;
    profiles["Default"] = makeDefaultProfile();

    QJsonObject root;
    root["version"] = 1;
    root["active_profile"] = "Default";
    root["profiles"] = profiles;
    root["global_tools_automation"] = AutomationConfig::normalized(QJsonObject{});
    return root;
}

QString resolvedProfileName(
    const QJsonObject &root,
    const QString &requested
)
{
    if (!requested.trimmed().isEmpty())
        return requested.trimmed();

    return root
        .value("active_profile")
        .toString("Default");
}

QJsonObject ensureProfile(QJsonObject profile)
{
    if (profile.isEmpty())
        profile = makeDefaultProfile();

    if (!profile.contains("config"))
        profile["config"] = configToJson(ConfigData{});

    if (!profile.contains("dashboard"))
        profile["dashboard"] = dashboardToJson(DashboardData{});

    if (!profile.contains("lineup"))
        profile["lineup"] = QJsonArray();

    return profile;
}
}

ProfileManager::ProfileManager(QObject *parent)
    : QObject(parent)
{
    QDir dir(QCoreApplication::applicationDirPath());
    QString projectRoot;

    for (int i = 0; i < 5; ++i)
    {
        if (QFile::exists(dir.filePath("CMakeLists.txt")))
        {
            projectRoot = dir.absolutePath();
            break;
        }

        if (!dir.cdUp())
            break;
    }

    if (projectRoot.isEmpty())
        projectRoot = QCoreApplication::applicationDirPath();

    const QString dataDir =
        QDir(projectRoot).filePath("data");

    QDir().mkpath(dataDir);

    m_storagePath =
        QDir(dataDir).filePath("profiles.json");

    if (!QFile::exists(m_storagePath))
    {
        writeRoot(makeDefaultRoot());
    }
    else
    {
        // v14 migration: Spell Drop Mode sekarang profile-backed.
        // Profile lama belum punya field ini. Supaya pilihan v12/v13 tidak hilang,
        // seed sekali dari geometry global milik resolution profile tersebut.
        QJsonObject root = readRoot();
        QJsonObject profiles =
            root.value("profiles")
                .toObject();

        const QString geometryPath =
            QDir(dataDir)
                .filePath(
                    "global/resolution_geometry.json"
                );

        QJsonObject presets;
        QFile geometryFile(
            geometryPath
        );

        if (
            geometryFile.open(
                QIODevice::ReadOnly
            )
        )
        {
            QJsonParseError parseError;
            const QJsonDocument document =
                QJsonDocument::fromJson(
                    geometryFile.readAll(),
                    &parseError
                );

            if (
                parseError.error
                    ==
                QJsonParseError::NoError
                &&
                document.isObject()
            )
            {
                presets =
                    document.object()
                        .value("presets")
                        .toObject();
            }
        }

        bool changed = false;

        for (
            auto it = profiles.begin();
            it != profiles.end();
            ++it
        )
        {
            QJsonObject profile =
                it.value()
                    .toObject();

            QJsonObject dashboard =
                profile.value("dashboard")
                    .toObject();

            if (
                dashboard.contains(
                    "spell_drop_mode"
                )
            )
            {
                continue;
            }

            QString resolution =
                profile.value("config")
                    .toObject()
                    .value("resolution")
                    .toString("1920x1080")
                    .trimmed()
                    .toLower();

            resolution.remove(' ');

            QString mode =
                presets.value(resolution)
                    .toObject()
                    .value("spell_drop_mode")
                    .toString("BASE_CENTER")
                    .trimmed()
                    .toUpper();

            if (
                mode != "CUSTOM_POINTS"
            )
            {
                mode = "BASE_CENTER";
            }

            dashboard[
                "spell_drop_mode"
            ] = mode;

            profile[
                "dashboard"
            ] = dashboard;

            profiles[it.key()] =
                profile;

            changed = true;
        }

        if (changed)
        {
            root["profiles"] =
                profiles;

            writeRoot(root);
        }
    }

    // v1.1: migrate Tools -> Automation to one shared policy once.
    // A backup is retained; each legacy profile section remains untouched.
    // Do not overwrite an existing global policy when profiles change.
    {
        QLockFile lock(m_storagePath + ".lock");
        lock.setStaleLockTime(10000);
        if (lock.tryLock(5000)) {
            QJsonObject root = readRoot();
            if (!root.value("global_tools_automation").isObject()) {
                const QString backupPath = m_storagePath + ".before-global-tools.bak";
                if (!QFile::exists(backupPath))
                    QFile::copy(m_storagePath, backupPath);
                root["global_tools_automation"] = initialGlobalAutomation(root);
                writeRoot(root);
            }
        }
    }

    // v24: active profile adalah state PER PROSES. Nilai dari JSON hanya
    // dipakai sebagai pilihan awal saat window dibuat. Setelah itu instance lain
    // boleh memilih profile berbeda tanpa mengubah target runtime proses ini.
    const QJsonObject initialRoot = readRoot();
    const QJsonObject initialProfiles = initialRoot.value("profiles").toObject();
    QString initialActive = initialRoot.value("active_profile").toString("Default").trimmed();
    if (initialActive.isEmpty() || !initialProfiles.contains(initialActive))
        initialActive = "Default";
    m_activeProfile = initialActive;
}

QString ProfileManager::storagePath() const
{
    return m_storagePath;
}

QString ProfileManager::activeProfile() const
{
    const QString value = m_activeProfile.trimmed();
    return value.isEmpty() ? QStringLiteral("Default") : value;
}

QStringList ProfileManager::profileNames() const
{
    const QJsonObject root = readRoot();
    const QJsonObject profiles =
        root.value("profiles").toObject();

    QStringList names = profiles.keys();
    names.sort(Qt::CaseInsensitive);

    if (names.removeOne("Default"))
        names.prepend("Default");

    if (names.isEmpty())
        names << "Default";

    return names;
}

QJsonObject ProfileManager::readRoot() const
{
    QFile file(m_storagePath);

    if (!file.open(QIODevice::ReadOnly))
        return makeDefaultRoot();

    const QByteArray raw = file.readAll();

    QJsonParseError error;
    const QJsonDocument document =
        QJsonDocument::fromJson(raw, &error);

    if (
        error.error != QJsonParseError::NoError
        || !document.isObject()
    )
    {
        return makeDefaultRoot();
    }

    QJsonObject root = document.object();
    QJsonObject profiles =
        root.value("profiles").toObject();

    if (!profiles.contains("Default"))
        profiles["Default"] = makeDefaultProfile();

    root["profiles"] = profiles;

    QString active =
        root.value("active_profile")
            .toString("Default");

    if (!profiles.contains(active))
        root["active_profile"] = "Default";

    return root;
}

bool ProfileManager::writeRoot(
    const QJsonObject &root
) const
{
    QJsonObject output = root;
    if (!output.value("global_tools_automation").isObject())
        output["global_tools_automation"] = initialGlobalAutomation(output);
    // Preserve the original JSON before the first migration, including when
    // a legacy spell-mode migration happens earlier in the constructor.
    const QString backupPath = m_storagePath + ".before-global-tools.bak";
    if (!QFile::exists(backupPath) && QFile::exists(m_storagePath)) {
        QFile existing(m_storagePath);
        if (existing.open(QIODevice::ReadOnly)) {
            const QJsonDocument oldDocument = QJsonDocument::fromJson(existing.readAll());
            if (oldDocument.isObject() &&
                !oldDocument.object().value("global_tools_automation").isObject()) {
                QFile::copy(m_storagePath, backupPath);
            }
        }
    }
    QFileInfo info(m_storagePath);
    QDir().mkpath(info.absolutePath());

    QSaveFile file(m_storagePath);

    if (!file.open(QIODevice::WriteOnly))
        return false;

    file.write(
        QJsonDocument(output)
            .toJson(QJsonDocument::Indented)
    );

    return file.commit();
}

bool ProfileManager::setActiveProfile(
    const QString &name
)
{
    const QString cleanName =
        name.trimmed();

    if (cleanName.isEmpty())
        return false;

    const QJsonObject root = readRoot();

    const QJsonObject profiles =
        root.value("profiles").toObject();

    if (!profiles.contains(cleanName))
        return false;

    // v24: LOAD profile hanya mengubah state lokal proses. Jangan menulis
    // active_profile global, karena window Melati lain bisa sedang memakai profile lain.
    m_activeProfile = cleanName;
    emit activeProfileChanged(cleanName);
    return true;
}

ConfigData ProfileManager::loadConfig(
    const QString &profileName
) const
{
    if (profileName.trimmed().isEmpty() && m_sessionOverrideEnabled)
        return m_sessionConfig;

    const QJsonObject root = readRoot();
    const QString name = profileName.trimmed().isEmpty()
        ? activeProfile()
        : profileName.trimmed();

    const QJsonObject profile =
        root.value("profiles")
            .toObject()
            .value(name)
            .toObject();

    ConfigData config = configFromJson(profile.value("config").toObject());
    // Runtime receives the global Tools policy regardless of profile name.
    // A read-only fallback permits old profiles even if the one-time migration
    // could not write the file yet.
    config.automation = root.value("global_tools_automation").isObject()
        ? AutomationConfig::normalized(root.value("global_tools_automation").toObject())
        : initialGlobalAutomation(root);
    return config;
}

QJsonObject ProfileManager::loadToolsAutomation() const
{
    const QJsonObject root = readRoot();
    return root.value("global_tools_automation").isObject()
        ? AutomationConfig::normalized(root.value("global_tools_automation").toObject())
        : initialGlobalAutomation(root);
}

bool ProfileManager::saveToolsAutomation(const QJsonObject &automation)
{
    QLockFile lock(m_storagePath + ".lock");
    lock.setStaleLockTime(10000);
    if (!lock.tryLock(5000)) {
        emit profileSaveFinished(activeProfile(), "tools", false);
        return false;
    }
    QJsonObject root = readRoot();
    root["global_tools_automation"] = AutomationConfig::normalized(automation);
    const bool ok = writeRoot(root);
    emit profileSaveFinished(activeProfile(), "tools", ok);
    return ok;
}

DashboardData ProfileManager::loadDashboard(
    const QString &profileName
) const
{
    if (profileName.trimmed().isEmpty() && m_sessionOverrideEnabled)
        return m_sessionDashboard;

    const QJsonObject root = readRoot();
    const QString name = profileName.trimmed().isEmpty()
        ? activeProfile()
        : profileName.trimmed();

    const QJsonObject profile =
        root.value("profiles")
            .toObject()
            .value(name)
            .toObject();

    return dashboardFromJson(
        profile.value("dashboard").toObject()
    );
}

LineupData ProfileManager::loadLineup(
    const QString &profileName
) const
{
    if (profileName.trimmed().isEmpty() && m_sessionOverrideEnabled)
        return m_sessionLineup;

    const QJsonObject root = readRoot();
    const QString name = profileName.trimmed().isEmpty()
        ? activeProfile()
        : profileName.trimmed();

    const QJsonObject profile =
        root.value("profiles")
            .toObject()
            .value(name)
            .toObject();

    return lineupFromJson(
        profile.value("lineup").toArray()
    );
}

bool ProfileManager::saveConfig(
    const ConfigData &config
)
{
    QLockFile lock(m_storagePath + ".lock");
    lock.setStaleLockTime(10000);
    if (!lock.tryLock(5000)) {
        emit profileSaveFinished(activeProfile(), "config", false);
        return false;
    }

    QJsonObject root = readRoot();

    const QString name = activeProfile();

    QJsonObject profiles =
        root.value("profiles").toObject();

    QJsonObject profile =
        ensureProfile(
            profiles.value(name).toObject()
        );

    profile["config"] =
        configToJson(config);

    profiles[name] = profile;
    root["profiles"] = profiles;
    root["active_profile"] = name;
    root["version"] = 1;

    const bool ok = writeRoot(root);
    emit profileSaveFinished(name, "config", ok);
    return ok;
}

bool ProfileManager::saveDashboard(
    const DashboardData &dashboard
)
{
    QLockFile lock(m_storagePath + ".lock");
    lock.setStaleLockTime(10000);
    if (!lock.tryLock(5000)) {
        emit profileSaveFinished(activeProfile(), "dashboard", false);
        return false;
    }

    QJsonObject root = readRoot();

    const QString name = activeProfile();

    QJsonObject profiles =
        root.value("profiles").toObject();

    QJsonObject profile =
        ensureProfile(
            profiles.value(name).toObject()
        );

    profile["dashboard"] =
        dashboardToJson(dashboard);

    profiles[name] = profile;
    root["profiles"] = profiles;
    root["active_profile"] = name;
    root["version"] = 1;

    const bool ok = writeRoot(root);
    emit profileSaveFinished(name, "dashboard", ok);
    return ok;
}

bool ProfileManager::saveLineup(
    const LineupData &lineup
)
{
    QLockFile lock(m_storagePath + ".lock");
    lock.setStaleLockTime(10000);
    if (!lock.tryLock(5000)) {
        emit profileSaveFinished(activeProfile(), "lineup", false);
        return false;
    }

    QJsonObject root = readRoot();

    const QString name = activeProfile();

    QJsonObject profiles =
        root.value("profiles").toObject();

    QJsonObject profile =
        ensureProfile(
            profiles.value(name).toObject()
        );

    profile["lineup"] =
        lineupToJson(lineup);

    profiles[name] = profile;
    root["profiles"] = profiles;
    root["active_profile"] = name;
    root["version"] = 1;

    const bool ok = writeRoot(root);
    emit profileSaveFinished(name, "lineup", ok);
    return ok;
}

bool ProfileManager::saveProfile(
    const QString &name,
    const ConfigData &config,
    const DashboardData &dashboard,
    const LineupData &lineup
)
{
    const QString cleanName =
        name.trimmed();

    if (cleanName.isEmpty())
        return false;

    QLockFile lock(m_storagePath + ".lock");
    lock.setStaleLockTime(10000);
    if (!lock.tryLock(5000)) {
        emit profileSaveFinished(cleanName, "all", false);
        return false;
    }

    QJsonObject root = readRoot();

    QJsonObject profiles =
        root.value("profiles").toObject();

    QJsonObject profile =
        ensureProfile(
            profiles.value(cleanName).toObject()
        );

    profile["config"] =
        configToJson(config);

    profile["dashboard"] =
        dashboardToJson(dashboard);

    profile["lineup"] =
        lineupToJson(lineup);

    profiles[cleanName] = profile;

    root["profiles"] = profiles;
    root["active_profile"] = cleanName;
    root["version"] = 1;

    const bool ok = writeRoot(root);
    if (ok) {
        m_activeProfile = cleanName;
        emit activeProfileChanged(cleanName);
    }
    emit profileSaveFinished(cleanName, "all", ok);
    return ok;
}

void ProfileManager::setSessionOverride(
    const ConfigData &config,
    const DashboardData &dashboard,
    const LineupData &lineup
)
{
    m_sessionConfig = config;
    m_sessionDashboard = dashboard;
    m_sessionLineup = lineup;
    m_sessionOverrideEnabled = true;
}

void ProfileManager::clearSessionOverride()
{
    m_sessionOverrideEnabled = false;
}

bool ProfileManager::deleteProfile(
    const QString &name
)
{
    const QString cleanName =
        name.trimmed();

    if (
        cleanName.isEmpty()
        ||
        cleanName.compare(
            "Default",
            Qt::CaseInsensitive
        ) == 0
    )
    {
        return false;
    }

    QLockFile lock(m_storagePath + ".lock");
    lock.setStaleLockTime(10000);
    if (!lock.tryLock(5000))
        return false;

    QJsonObject root = readRoot();

    QJsonObject profiles =
        root.value("profiles").toObject();

    if (!profiles.contains(cleanName))
        return false;

    profiles.remove(cleanName);

    if (!profiles.contains("Default"))
        profiles["Default"] = makeDefaultProfile();

    root["profiles"] = profiles;

    if (
        root.value("active_profile")
            .toString("Default")
        ==
        cleanName
    )
    {
        root["active_profile"] = "Default";
    }

    const bool ok = writeRoot(root);
    if (ok && m_activeProfile == cleanName) {
        m_activeProfile = "Default";
        emit activeProfileChanged(m_activeProfile);
    }
    return ok;
}
