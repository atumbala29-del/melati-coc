#pragma once

#include <QJsonObject>
#include <QString>

class ProfileManager;

class GeometryStore
{
public:
    explicit GeometryStore(
        ProfileManager *profileManager
    );

    QString normalizeResolution(
        const QString &resolution
    ) const;

    QJsonObject loadPreset(
        const QString &resolution
    ) const;

    bool savePreset(
        const QString &resolution,
        const QJsonObject &geometry
    ) const;

    QString spellDropMode(
        const QString &resolution
    ) const;

    bool setSpellDropMode(
        const QString &resolution,
        const QString &mode
    ) const;

    QString storagePath() const;

private:
    ProfileManager *m_profileManager =
        nullptr;
};
