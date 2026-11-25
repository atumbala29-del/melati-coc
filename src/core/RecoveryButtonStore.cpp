#include "RecoveryButtonStore.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QLockFile>
#include <QSaveFile>
#include <QSet>
#include <QtGlobal>

namespace
{
QJsonObject makeButton(
    const QString &role,
    const QString &name,
    double waitSeconds,
    int clickCount
)
{
    QJsonObject button;
    button["role"] = role;
    button["name"] = name;
    button["enabled"] = true;
    button["wait_seconds"] = waitSeconds;
    button["click_count"] = clickCount;
    return button;
}
}

QJsonObject RecoveryButtonStore::defaultRoot()
{
    QJsonArray buttons;
    buttons.append(makeButton("try_again", "Try Again", 10.0, 2));
    buttons.append(makeButton("reload_game", "Reload Game", 20.0, 2));
    buttons.append(makeButton("close_popup", "Close Popup", 2.0, 1));
    buttons.append(makeButton("ok_popup", "OK Popup", 2.0, 1));
    buttons.append(makeButton("return_home", "Return Home", 5.0, 1));

    QJsonObject root;
    root["version"] = 1;
    root["buttons"] = buttons;
    return root;
}

QJsonObject RecoveryButtonStore::normalizedRoot(
    const QJsonObject &root
)
{
    if (!root.value("buttons").isArray())
        return defaultRoot();

    QJsonArray normalized;
    QSet<QString> usedRoles;

    for (const QJsonValue &value : root.value("buttons").toArray())
    {
        if (!value.isObject())
            continue;

        const QJsonObject source = value.toObject();
        const QString role = source.value("role")
            .toString()
            .trimmed()
            .toLower();

        if (role.isEmpty() || usedRoles.contains(role))
            continue;

        usedRoles.insert(role);

        QString name = source.value("name").toString().trimmed();
        if (name.isEmpty())
            name = role;

        QJsonObject button;
        button["role"] = role;
        button["name"] = name;
        button["enabled"] = source.value("enabled").toBool(true);
        button["wait_seconds"] = qBound(
            0.0,
            source.value("wait_seconds").toDouble(2.0),
            60.0
        );
        button["click_count"] = qBound(
            1,
            source.value("click_count").toInt(1),
            3
        );
        normalized.append(button);
    }

    QJsonObject result;
    result["version"] = 1;
    result["buttons"] = normalized;
    return result;
}

QJsonObject RecoveryButtonStore::load(const QString &path)
{
    QFile file(path);

    if (!file.open(QIODevice::ReadOnly))
        return defaultRoot();

    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(
        file.readAll(),
        &error
    );

    if (
        error.error != QJsonParseError::NoError
        ||
        !document.isObject()
    )
    {
        return defaultRoot();
    }

    return normalizedRoot(document.object());
}

bool RecoveryButtonStore::save(
    const QString &path,
    const QJsonObject &root,
    QString *error
)
{
    if (path.trimmed().isEmpty())
    {
        if (error)
            *error = "Path Recovery Buttons kosong.";
        return false;
    }

    QDir().mkpath(QFileInfo(path).absolutePath());

    QLockFile lock(path + ".lock");
    lock.setStaleLockTime(30000);

    if (!lock.tryLock(3000))
    {
        if (error)
            *error = "Recovery Buttons sedang ditulis oleh instance Melati lain.";
        return false;
    }

    QSaveFile file(path);

    if (!file.open(QIODevice::WriteOnly))
    {
        if (error)
            *error = file.errorString();
        return false;
    }

    file.write(
        QJsonDocument(normalizedRoot(root))
            .toJson(QJsonDocument::Indented)
    );

    if (!file.commit())
    {
        if (error)
            *error = file.errorString();
        return false;
    }

    return true;
}

QJsonArray RecoveryButtonStore::buttons(
    const QJsonObject &root
)
{
    return normalizedRoot(root)
        .value("buttons")
        .toArray();
}
