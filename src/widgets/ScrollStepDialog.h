#pragma once
#include <QDialog>
#include <QImage>
#include <QJsonObject>
#include <QStringList>
#include <functional>

class ScrollStepDialog : public QDialog {
public:
    using Capture = std::function<QImage(QString *)>;
    ScrollStepDialog(const QJsonObject &step, const QStringList &roles,
                     Capture capture, QWidget *parent = nullptr);
    QJsonObject resultStep() const { return m_result; }
private:
    QJsonObject m_result;
};
