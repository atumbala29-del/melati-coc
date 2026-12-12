#pragma once

#include "../core/ProfileManager.h"

#include <QWidget>

class AssetLibrary;
class ProfileManager;
class QComboBox;
class QDoubleSpinBox;
class QFrame;
class QLabel;
class QPushButton;
class QSpinBox;
class QVBoxLayout;

class LineupPage : public QWidget
{
    Q_OBJECT

public:
    explicit LineupPage(
        ProfileManager *profileManager,
        AssetLibrary *assetLibrary,
        QWidget *parent = nullptr
    );

    LineupData currentData() const;

    void setData(
        const LineupData &lineup
    );

    void reloadFromProfile();
    void reloadAssetChoices();

private:
    void renderRows();
    void saveToProfile();

    void addSelectedAsset();
    void clearAll();

    void moveItem(
        int index,
        int delta
    );

    void removeItem(
        int index
    );

    void changeQty(
        int index,
        int delta
    );

    void replaceRowAsset(
        int index,
        const QString &assetId
    );

    void setHeroSkillAfterSpells(
        int index,
        int spellCount
    );

    void setHeroSkillClicks(int index, int clicks);
    void setHeroSkillDelaySeconds(int index, double seconds);

    void setSpellDelaySeconds(
        int index,
        double seconds
    );

    QString selectedAssetId() const;

    QString typeFromCategory(
        const QString &category
    ) const;

    ProfileManager *m_profileManager = nullptr;
    AssetLibrary *m_assetLibrary = nullptr;

    bool m_loading = false;
    quint64 m_rowGeneration = 0;

    LineupData m_lineup;

    QComboBox *m_assetCombo = nullptr;
    QSpinBox *m_qtySpin = nullptr;
    QPushButton *m_addButton = nullptr;
    QLabel *m_assetHint = nullptr;
    QLabel *m_troopCount = nullptr;
    QLabel *m_heroCount = nullptr;
    QLabel *m_spellCount = nullptr;

    QVBoxLayout *m_rowsLayout = nullptr;
    QFrame *m_rowsHost = nullptr;
};
