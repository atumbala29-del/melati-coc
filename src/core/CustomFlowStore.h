#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QString>
#include <QStringList>

class CustomFlowStore
{
public:
    static QJsonObject load(const QString &path);
    static bool save(const QString &path, const QJsonObject &root, QString *error = nullptr);

    static QJsonArray flows(const QJsonObject &root);
    static QJsonObject flowById(const QJsonObject &root, const QString &flowId);
    static QString flowName(const QJsonObject &root, const QString &flowId);

    static QStringList builtInFlowIds();
    static QString builtInFlowName(const QString &flowId);

    static bool validateNoCycles(const QJsonObject &root, QString *error = nullptr);
};
