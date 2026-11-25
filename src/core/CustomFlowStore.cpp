#include "CustomFlowStore.h"

#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QLockFile>
#include <QSaveFile>
#include <QHash>
#include <QSet>
#include <functional>

QJsonObject CustomFlowStore::load(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        QJsonObject root;
        root["version"] = 1;
        root["flows"] = QJsonArray();
        return root;
    }

    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError || !doc.isObject()) {
        QJsonObject root;
        root["version"] = 1;
        root["flows"] = QJsonArray();
        return root;
    }

    QJsonObject root = doc.object();
    if (!root.value("flows").isArray())
        root["flows"] = QJsonArray();
    if (!root.contains("version"))
        root["version"] = 1;
    return root;
}

bool CustomFlowStore::save(const QString &path, const QJsonObject &root, QString *error)
{
    if (path.trimmed().isEmpty()) {
        if (error) *error = "Path custom flow kosong.";
        return false;
    }

    QDir().mkpath(QFileInfo(path).absolutePath());
    QLockFile lock(path + ".lock");
    lock.setStaleLockTime(30000);
    if (!lock.tryLock(3000)) {
        if (error) *error = "Custom Flow sedang ditulis oleh instance Melati lain.";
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

QJsonArray CustomFlowStore::flows(const QJsonObject &root)
{
    return root.value("flows").toArray();
}

QJsonObject CustomFlowStore::flowById(const QJsonObject &root, const QString &flowId)
{
    const QString wanted = flowId.trimmed();
    for (const QJsonValue &value : flows(root)) {
        if (!value.isObject()) continue;
        const QJsonObject flow = value.toObject();
        if (flow.value("id").toString().trimmed() == wanted)
            return flow;
    }
    return {};
}

QString CustomFlowStore::flowName(const QJsonObject &root, const QString &flowId)
{
    const QString builtIn = builtInFlowName(flowId);
    if (!builtIn.isEmpty()) return builtIn;
    const QJsonObject flow = flowById(root, flowId);
    return flow.value("name").toString(flowId);
}

QStringList CustomFlowStore::builtInFlowIds()
{
    return {"flow_biasa", "flow_rank", "battle_flow", "return_home"};
}

QString CustomFlowStore::builtInFlowName(const QString &flowId)
{
    const QString id = flowId.trimmed().toLower();
    if (id == "flow_biasa") return "Flow Biasa";
    if (id == "flow_rank") return "Flow Rank";
    if (id == "battle_flow") return "Battle Flow";
    if (id == "return_home") return "After Return Home";
    return {};
}

bool CustomFlowStore::validateNoCycles(const QJsonObject &root, QString *error)
{
    QHash<QString, QStringList> graph;
    const QJsonArray all = flows(root);

    for (const QJsonValue &value : all) {
        if (!value.isObject()) continue;
        const QJsonObject flow = value.toObject();
        const QString id = flow.value("id").toString().trimmed();
        if (id.isEmpty()) continue;
        graph[id];

        const QJsonArray steps = flow.value("steps").toArray();
        for (const QJsonValue &stepValue : steps) {
            const QJsonObject step = stepValue.toObject();
            if (step.value("action").toString().trimmed().toUpper() == "RUN_FLOW") {
                const QString target = step.value("flow_id").toString().trimmed();
                if (!target.isEmpty()) graph[id].append(target);
            }
        }

        if (flow.value("after_complete").toString().trimmed().toUpper() == "RUN_FLOW") {
            const QString target = flow.value("next_flow_id").toString().trimmed();
            if (!target.isEmpty()) graph[id].append(target);
        }

        if (flow.value("trigger_type").toString().trimmed().toUpper() == "AFTER_FLOW") {
            const QString parent = flow.value("after_flow_id").toString().trimmed();
            if (!parent.isEmpty() && !builtInFlowIds().contains(parent))
                graph[parent].append(id);
        }
    }

    QSet<QString> visiting;
    QSet<QString> visited;
    QStringList stack;

    std::function<bool(const QString &)> dfs = [&](const QString &id) -> bool {
        if (visited.contains(id)) return true;
        if (visiting.contains(id)) {
            if (error) {
                QStringList cycle = stack;
                cycle.append(id);
                *error = QString("Cycle flow terdeteksi: %1").arg(cycle.join(" -> "));
            }
            return false;
        }
        visiting.insert(id);
        stack.append(id);
        for (const QString &target : graph.value(id)) {
            if (!graph.contains(target)) continue;
            if (!dfs(target)) return false;
        }
        stack.removeLast();
        visiting.remove(id);
        visited.insert(id);
        return true;
    };

    for (auto it = graph.constBegin(); it != graph.constEnd(); ++it) {
        if (!dfs(it.key())) return false;
    }
    return true;
}
