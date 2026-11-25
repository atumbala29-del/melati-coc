#pragma once
#include <QWidget>
#include <QJsonObject>
#include "../widgets/ScrollStepDialog.h"
class QTreeWidget;
class QLabel;

class WallFlowPage : public QWidget {
public:
    WallFlowPage(const QString &path, const QStringList &roles,
                 ScrollStepDialog::Capture capture, QWidget *parent=nullptr);
    void refresh();
    void setRuntimeRunning(bool running);
private:
    QString m_path;
    QStringList m_roles;
    ScrollStepDialog::Capture m_capture;
    QJsonObject m_root;
    QTreeWidget *m_tree=nullptr;
    QLabel *m_status=nullptr;
    QWidget *m_actions=nullptr;
    bool m_running=false;
    bool m_loadFailed=false;
    std::function<void()> m_updateButtons;
    bool save(const QJsonObject &root, int selection);
    void edit(int index);
    void move(int delta);
};
