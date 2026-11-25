#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QString>

class BattlePopupStore
{
public:
    static QJsonObject load(const QString &path);
    static bool save(const QString &path, const QJsonObject &root, QString *error = nullptr);

    static QJsonArray watchers(const QJsonObject &root);
    static bool enabled(const QJsonObject &root);
};
