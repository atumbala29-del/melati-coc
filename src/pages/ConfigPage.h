#pragma once

#include "../core/ProfileManager.h"

#include <QWidget>

class QComboBox;
class QLineEdit;
class QSpinBox;
class ProfileManager;

class ConfigPage : public QWidget
{
    Q_OBJECT

public:
    explicit ConfigPage(ProfileManager *profileManager, QWidget *parent = nullptr);

    ConfigData currentData() const;
    void setData(const ConfigData &config);
    void reloadFromProfile();

signals:
    void resolutionChanged(
        const QString &resolution
    );

private:
    void buildUi();
    void saveToProfile();

    ProfileManager *m_profileManager = nullptr;
    bool m_loading = false;

    QLineEdit *m_adbPathEdit = nullptr;
    QSpinBox *m_portSpin = nullptr;
    QComboBox *m_resolutionCombo = nullptr;
    QSpinBox *m_minLootGoldSpin = nullptr;
    QSpinBox *m_minLootElixirSpin = nullptr;
    QSpinBox *m_minUpgradeGoldSpin = nullptr;
    QSpinBox *m_minUpgradeElixirSpin = nullptr;
    QSpinBox *m_extraClickSpin = nullptr;
    QSpinBox *m_surrenderTimeSpin = nullptr;
};
