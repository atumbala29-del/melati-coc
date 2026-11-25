#pragma once

#include <QObject>
#include <QRect>
#include <QString>
#include <functional>
#include <utility>

#include <opencv2/core.hpp>

class AssetLibrary;
class ProfileManager;
class VisionEngine;

struct HomeOcrDebugResult
{
    qint64 gold = 0;
    qint64 elixir = 0;
    QString goldRaw;
    QString elixirRaw;
    QString error;
    QString tesseractPath;
    QString diagnostic;
    int attempts = 0;
};

struct HomeResourceResult
{
    qint64 gold = 0;
    qint64 elixir = 0;
    QString diagnostic;
    QString error;
};

struct EnemyLootResult
{
    QString diagnostic;
    qint64 gold = 0;
    qint64 elixir = 0;
    QString error;
};

class OcrEngine : public QObject
{
    Q_OBJECT

public:
    explicit OcrEngine(
        ProfileManager *profileManager,
        AssetLibrary *assetLibrary,
        VisionEngine *visionEngine,
        QObject *parent = nullptr
    );

    HomeOcrDebugResult debugHomeResources() const;
    HomeOcrDebugResult debugEnemyLoot() const;

    HomeResourceResult readHomeResources() const;

    EnemyLootResult readEnemyLoot() const;

    QString resolveTesseractPath() const;
    void setStopCheck(std::function<bool()> stop) { m_stopCheck = std::move(stop); }

private:
    std::function<bool()> m_stopCheck;
    ProfileManager *m_profileManager = nullptr;
    AssetLibrary *m_assetLibrary = nullptr;
    VisionEngine *m_visionEngine = nullptr;

    struct HomeAreas
    {
        QRect gold;
        QRect elixir;
    };

    struct LootAreas
    {
        QRect gold;
        QRect elixir;
    };

    HomeAreas homeAreas(
        QString *error = nullptr
    ) const;

    LootAreas lootAreas(
        QString *error = nullptr
    ) const;

    cv::Mat processResourceOcr(const cv::Mat &crop) const;

    struct OcrReading
    {
        QString digits;
        double confidence = -1;
        QString error;
    };

    OcrReading runTesseract(const QString &imagePath, const QString &tesseract, int psm, int &calls) const;
    HomeOcrDebugResult readSinglePair(bool enemy, bool debug) const;

    qint64 parsedDigits(
        const QString &text
    ) const;

    QString projectRoot() const;

    QString debugPath(
        const QString &name
    ) const;
};
