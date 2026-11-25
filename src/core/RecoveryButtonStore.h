#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QString>

class RecoveryButtonStore
{
public:
    static QJsonObject defaultRoot();
    static QJsonObject load(const QString &path);
    static bool save(
        const QString &path,
        const QJsonObject &root,
        QString *error = nullptr
    );

    static QJsonArray buttons(const QJsonObject &root);

private:
    static QJsonObject normalizedRoot(const QJsonObject &root);
};
