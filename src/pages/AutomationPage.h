#pragma once
#include <QWidget>
#include <QJsonObject>
#include <QMap>
class ProfileManager;class AssetLibrary;class VisionEngine;class OcrEngine;
class QComboBox;class QDoubleSpinBox;class QCheckBox;class QLabel;class QTreeWidget;class QListWidget;
class AutomationStepsEditor;
class AutomationPage : public QWidget {
public:
    AutomationPage(ProfileManager *,AssetLibrary *,VisionEngine *,OcrEngine *,QWidget *parent=nullptr);
    void reload();
    void setRuntimeRunning(bool running);
private:
    ProfileManager *m_profiles;AssetLibrary *m_assets;VisionEngine *m_vision;OcrEngine *m_ocr;
    QJsonObject m_draft;bool m_loading=false,m_running=false;
    QLabel *m_status;QWidget *m_body;QLabel *m_zoomSummary=nullptr;
    QMap<QString,QDoubleSpinBox *> m_numbers;
    QMap<QString,QComboBox *> m_counterAssets;
    QMap<QString,QLabel *> m_counterStatus;
    QMap<QString,QLabel *> m_upgradeMoreStatus;
    QComboBox *m_category,*m_resource,*m_zoomMethod;
    QCheckBox *m_autoZoom;
    QCheckBox *m_checkWorkerBeforeUpgrade=nullptr;
    QTreeWidget *m_targets;QListWidget *m_order;
    AutomationStepsEditor *m_event;
    bool save();
    void refreshZoomSummary();
    void refreshTargets();
    void editTarget(int index);
    void moveTarget(int delta);
    void selectCounterRegion(const QString &key);
    void testCounter(const QString &key);
    void selectUpgradeMoreArea(const QString &role);
    void testUpgradeMoreArea(const QString &role);
    void resetUpgradeMoreArea(const QString &role);
    void refreshUpgradeMoreStatuses();
    QJsonObject counter(const QString &key) const;
};
