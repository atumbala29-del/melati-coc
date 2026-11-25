#pragma once
#include <QJsonObject>
#include <QJsonArray>
#include <QString>
#include <functional>

class WallFlowStore {
public:
    enum class StepResult { Success, Missing, Failed };
    struct Hooks {
        std::function<bool()> stopped;
        std::function<StepResult(const QJsonObject &)> execute;
        std::function<void(const QString &)> log;
    };
    static QJsonArray defaults();
    static QJsonObject upgraded(const QJsonObject &root);
    static bool run(const QJsonArray &steps, const Hooks &hooks, QString *error = nullptr);
    static QJsonObject load(const QString &path, QString *error = nullptr);
    static bool validate(const QJsonArray &steps, QString *error = nullptr);
    static bool save(const QString &path, const QJsonObject &root, QString *error = nullptr);
};
