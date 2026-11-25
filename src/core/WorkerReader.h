#pragma once
#include "AutomationConfig.h"
#include <QImage>
#include <functional>
class AssetLibrary;
class VisionEngine;
class OcrEngine;
namespace WorkerReader {
WorkerCount readCounterCrop(const QImage &crop, const QString &tesseractExe,
    const std::function<bool()> &stopped = {});
WorkerCount read(const QJsonObject &counter,const QImage &screen,
    AssetLibrary *assets,VisionEngine *vision,OcrEngine *ocr,
    const std::function<bool()> &stopped = {});
}
