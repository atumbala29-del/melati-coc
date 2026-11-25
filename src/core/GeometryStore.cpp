#include "GeometryStore.h"

#include "ProfileManager.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

GeometryStore::GeometryStore(
    ProfileManager *profileManager
)
    : m_profileManager(
          profileManager
      )
{
}

QString GeometryStore::normalizeResolution(
    const QString &resolution
) const
{
    QString text =
        resolution
            .trimmed()
            .toLower();

    text.remove(' ');

    const QStringList parts =
        text.split('x');

    if (parts.size() != 2)
        return "1920x1080";

    bool okWidth = false;
    bool okHeight = false;

    const int width =
        parts.at(0)
            .toInt(&okWidth);

    const int height =
        parts.at(1)
            .toInt(&okHeight);

    if (
        !okWidth
        ||
        !okHeight
        ||
        width <= 0
        ||
        height <= 0
    )
    {
        return "1920x1080";
    }

    return QString(
        "%1x%2"
    )
    .arg(width)
    .arg(height);
}

QString GeometryStore::storagePath() const
{
    if (!m_profileManager)
        return QString();

    const QFileInfo profilesFile(
        m_profileManager
            ->storagePath()
    );

    const QString globalDirectory =
        QDir(
            profilesFile
                .absolutePath()
        )
        .filePath("global");

    QDir().mkpath(
        globalDirectory
    );

    return QDir(
        globalDirectory
    )
    .filePath(
        "resolution_geometry.json"
    );
}

QJsonObject GeometryStore::loadPreset(
    const QString &resolution
) const
{
    const QString path =
        storagePath();

    if (path.isEmpty())
        return QJsonObject();

    QFile file(path);

    if (
        !file.open(
            QIODevice::ReadOnly
        )
    )
    {
        return QJsonObject();
    }

    QJsonParseError parseError;

    const QJsonDocument document =
        QJsonDocument::fromJson(
            file.readAll(),
            &parseError
        );

    if (
        parseError.error
            !=
        QJsonParseError::NoError
        ||
        !document.isObject()
    )
    {
        return QJsonObject();
    }

    return document
        .object()
        .value("presets")
        .toObject()
        .value(
            normalizeResolution(
                resolution
            )
        )
        .toObject();
}

bool GeometryStore::savePreset(
    const QString &resolution,
    const QJsonObject &geometry
) const
{
    const QString path =
        storagePath();

    if (path.isEmpty())
        return false;

    QJsonObject root;

    QFile current(path);

    if (
        current.open(
            QIODevice::ReadOnly
        )
    )
    {
        QJsonParseError parseError;

        const QJsonDocument document =
            QJsonDocument::fromJson(
                current.readAll(),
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
            root =
                document.object();
        }
    }

    QJsonObject presets =
        root
            .value("presets")
            .toObject();

    presets[
        normalizeResolution(
            resolution
        )
    ] =
        geometry;

    QJsonObject output;
    output["presets"] =
        presets;

    QSaveFile saveFile(path);

    if (
        !saveFile.open(
            QIODevice::WriteOnly
        )
    )
    {
        return false;
    }

    saveFile.write(
        QJsonDocument(output)
            .toJson(
                QJsonDocument::Indented
            )
    );

    return saveFile.commit();
}

QString GeometryStore::spellDropMode(
    const QString &resolution
) const
{
    const QString mode =
        loadPreset(
            resolution
        )
        .value(
            "spell_drop_mode"
        )
        .toString(
            "BASE_CENTER"
        )
        .trimmed()
        .toUpper();

    return mode
        ==
        "CUSTOM_POINTS"
        ? "CUSTOM_POINTS"
        : "BASE_CENTER";
}

bool GeometryStore::setSpellDropMode(
    const QString &resolution,
    const QString &mode
) const
{
    QJsonObject geometry =
        loadPreset(
            resolution
        );

    const QString normalizedMode =
        mode
            .trimmed()
            .toUpper()
            ==
        "CUSTOM_POINTS"
        ? "CUSTOM_POINTS"
        : "BASE_CENTER";

    geometry[
        "spell_drop_mode"
    ] =
        normalizedMode;

    return savePreset(
        resolution,
        geometry
    );
}
