#include "BattlePopupStore.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QLockFile>
#include <QSaveFile>

QJsonObject BattlePopupStore::load(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        QJsonObject root;
        root["version"] = 1;
        root["enabled"] = true;
        root["watchers"] = QJsonArray();
        return root;
    }

    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError || !document.isObject()) {
        QJsonObject root;
        root["version"] = 1;
        root["enabled"] = true;
        root["watchers"] = QJsonArray();
        return root;
    }

    QJsonObject root = document.object();
    if (!root.contains("version"))
        root["version"] = 1;
    if (!root.contains("enabled"))
        root["enabled"] = true;
    if (!root.value("watchers").isArray())
        root["watchers"] = QJsonArray();
    return root;
}

bool BattlePopupStore::save(const QString &path, const QJsonObject &root, QString *error)
{
    if (path.trimmed().isEmpty()) {
        if (error) *error = "Path Battle Popup Watcher kosong.";
        return false;
    }

    QDir().mkpath(QFileInfo(path).absolutePath());

    QLockFile lock(path + ".lock");
    lock.setStaleLockTime(30000);
    if (!lock.tryLock(3000)) {
        if (error) *error = "Battle Popup Watcher sedang ditulis oleh instance Melati lain.";
        return false;
    }

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        if (error) *error = file.errorString();
        return false;
    }

    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    if (!file.commit()) {
        if (error) *error = file.errorString();
        return false;
    }

    return true;
}

QJsonArray BattlePopupStore::watchers(const QJsonObject &root)
{
    return root.value("watchers").toArray();
}

bool BattlePopupStore::enabled(const QJsonObject &root)
{
    return root.value("enabled").toBool(true);
}
