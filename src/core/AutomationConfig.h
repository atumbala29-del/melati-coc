#pragma once
#include <QJsonArray>
#include <QJsonObject>
#include <QRect>
#include <QSize>
#include <QtGlobal>
#include <QString>
#include <QList>

struct WorkerCount {
    int available = -1;
    int total = -1;
    QString raw;
    QString error;
    bool valid() const { return error.isEmpty() && total > 0 && available >= 0 && available <= total; }
    bool ready() const { return valid() && available > 0; }
};

namespace AutomationConfig {
struct NumberSetting { const char *key; const char *label; double initial, minimum, maximum; int decimals; };
QList<NumberSetting> numberSettings();
QList<NumberSetting> priceColorSettings();
QJsonObject normalized(const QJsonObject &input);
double number(const QJsonObject &input, const QString &key);
QJsonArray defaultEventSteps();
QJsonArray defaultUpgradeSteps();
WorkerCount parseWorkerCount(const QString &raw);
WorkerCount agreeWorkerCounts(const QString &first, const QString &second);
QRect counterRect(const QJsonObject &counter, const QPoint &anchor, const QSize &frame);
// Cost areas are normalized to the matched Upgrade More button (not the screen).
QString upgradeMoreCostKey(const QString &role);
bool validUpgradeMoreCostRect(const QJsonArray &rect);
QJsonArray upgradeMoreCostRect(const QJsonObject &config, const QString &role);
bool validateSteps(const QJsonArray &steps, bool upgrade, QString *error = nullptr);
bool restartAllowed(int alreadyRestarted, int maximum);
bool wallCheckDue(qint64 completedBattles, qint64 lastCheckedBattle,
                  bool hasChecked, int everyAttacks);
QString chooseUnusedResource(bool goldActive, bool elixirActive,
                            bool usedGold, bool usedElixir, bool preferElixir);
int wallSelectionAfterAction(int selected, const QString &action);
QStringList upgradeOrder(const QJsonObject &input);
}
