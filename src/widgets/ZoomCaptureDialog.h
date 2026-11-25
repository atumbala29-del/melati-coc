#pragma once
#include <QDialog>
#include <QImage>
#include <QJsonObject>
class VisionEngine;
class ZoomCaptureDialog final : public QDialog {
public:
    ZoomCaptureDialog(const QImage &initialCapture, const QJsonObject &current,
                      VisionEngine *vision, QWidget *parent=nullptr);
    QJsonObject selectedConfig() const;
};
