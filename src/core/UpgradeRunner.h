#pragma once
#include "AutomationConfig.h"
#include <functional>
#include <optional>

namespace UpgradeRunner {
enum class Result { Completed, Unavailable, Failed, Uncertain, Stopped };
struct Hooks {
    std::function<bool()> stopped;
    std::function<bool(const QString &)> assetExists;
    std::function<WorkerCount()> worker;
    bool checkWorkerEnabled = true; // bypass only the OCR gate; preserve every other step
    std::function<bool(const QJsonObject &)> navigation;
    std::function<bool(const QString &)> click;
    std::function<std::optional<bool>(const QString &,double)> visible;
    std::function<void(const QString &)> log;
};
Result run(const QJsonObject &target,const Hooks &hooks,QString *error=nullptr);
}
