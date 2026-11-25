#pragma once
#include <QWidget>
#include <QJsonArray>
class AssetLibrary;
class VisionEngine;
class QTreeWidget;
class AutomationStepsEditor : public QWidget {
public:
    AutomationStepsEditor(AssetLibrary *assets,VisionEngine *vision,bool upgrade,QWidget *parent=nullptr);
    QJsonArray steps() const { return m_steps; }
    void setSteps(const QJsonArray &steps);
private:
    AssetLibrary *m_assets;VisionEngine *m_vision;bool m_upgrade;
    QJsonArray m_steps;QTreeWidget *m_tree;
    void refresh(int selection=-1);
    void edit(int index);
    void move(int delta);
};
