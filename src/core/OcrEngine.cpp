#include "OcrEngine.h"
#include "ResourceConsensus.h"

#include "AssetLibrary.h"
#include "ProfileManager.h"
#include "VisionEngine.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QProcessEnvironment>
#include <QStandardPaths>
#include <QImage>
#include <QElapsedTimer>

#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
QString normalizedResolution(
    const QString &value
)
{
    QString text =
        value
            .trimmed()
            .toLower();

    text.remove(' ');

    const QStringList parts =
        text.split('x');

    if (parts.size() != 2)
        return "1920x1080";

    bool okWidth = false;
    bool okHeight = false;

    const int width =
        parts.at(0)
            .toInt(&okWidth);

    const int height =
        parts.at(1)
            .toInt(&okHeight);

    if (
        !okWidth
        ||
        !okHeight
        ||
        width <= 0
        ||
        height <= 0
    )
    {
        return "1920x1080";
    }

    return QString(
        "%1x%2"
    )
    .arg(width)
    .arg(height);
}

QJsonObject readJsonObject(
    const QString &path
)
{
    QFile file(path);

    if (
        !file.open(
            QIODevice::ReadOnly
        )
    )
    {
        return QJsonObject();
    }

    const QJsonDocument document =
        QJsonDocument::fromJson(
            file.readAll()
        );

    if (!document.isObject())
        return QJsonObject();

    return document.object();
}

QRect rectFromArray(
    const QJsonValue &value
)
{
    const QJsonArray array =
        value.toArray();

    if (array.size() != 4)
        return QRect();

    const int x =
        array.at(0).toInt();

    const int y =
        array.at(1).toInt();

    const int width =
        array.at(2).toInt();

    const int height =
        array.at(3).toInt();

    if (
        width <= 0
        ||
        height <= 0
    )
    {
        return QRect();
    }

    return QRect(
        x,
        y,
        width,
        height
    );
}

cv::Mat qImageToBgr(
    const QImage &image
)
{
    if (image.isNull())
        return cv::Mat();

    QImage rgba =
        image.convertToFormat(
            QImage::Format_RGBA8888
        );

    cv::Mat rgbaMat(
        rgba.height(),
        rgba.width(),
        CV_8UC4,
        rgba.bits(),
        rgba.bytesPerLine()
    );

    cv::Mat bgr;

    cv::cvtColor(
        rgbaMat,
        bgr,
        cv::COLOR_RGBA2BGR
    );

    return bgr;
}


}

OcrEngine::OcrEngine(
    ProfileManager *profileManager,
    AssetLibrary *assetLibrary,
    VisionEngine *visionEngine,
    QObject *parent
)
    : QObject(parent),
      m_profileManager(profileManager),
      m_assetLibrary(assetLibrary),
      m_visionEngine(visionEngine)
{
}

QString OcrEngine::projectRoot() const
{
    if (m_assetLibrary)
    {
        const QString root =
            m_assetLibrary
                ->projectRoot()
                .trimmed();

        if (!root.isEmpty())
            return root;
    }

    return QCoreApplication::
        applicationDirPath();
}

QString OcrEngine::debugPath(
    const QString &name
) const
{
    QString resolvedName = name;

    // v24: file OCR runtime harus unik per proses. Dua Melati.exe yang OCR
    // bersamaan tidak boleh menulis/menghapus file temporary milik instance lain.
    if (resolvedName.startsWith("_runtime_", Qt::CaseInsensitive))
    {
        const QFileInfo info(resolvedName);
        const QString suffix = info.suffix();
        const QString base = info.completeBaseName();
        resolvedName = suffix.isEmpty()
            ? QString("%1_%2").arg(base).arg(QCoreApplication::applicationPid())
            : QString("%1_%2.%3")
                  .arg(base)
                  .arg(QCoreApplication::applicationPid())
                  .arg(suffix);
    }

    return QDir(
        projectRoot()
    )
    .filePath(resolvedName);
}

QString OcrEngine::resolveTesseractPath() const
{
    QStringList candidates;

    const QString appDir =
        QCoreApplication::
            applicationDirPath();

    candidates.append(
        QDir(appDir)
            .filePath(
                "tesseract/tesseract.exe"
            )
    );

    candidates.append(
        QDir(projectRoot())
            .filePath(
                "tesseract/tesseract.exe"
            )
    );

    // V21: development fallback. Portable/share build tetap selalu
    // membawa folder tesseract di samping Melati.exe, tetapi build lokal
    // juga boleh memakai instalasi standar Windows bila bundle belum ada.
    candidates.append(
        QStringLiteral(
            "C:/Program Files/Tesseract-OCR/tesseract.exe"
        )
    );
    candidates.append(
        QStringLiteral(
            "C:/Program Files (x86)/Tesseract-OCR/tesseract.exe"
        )
    );

    const QString systemExe =
        QStandardPaths::
            findExecutable(
                "tesseract.exe"
            );

    if (!systemExe.isEmpty())
        candidates.append(systemExe);

    const QString systemFallback =
        QStandardPaths::
            findExecutable(
                "tesseract"
            );

    if (!systemFallback.isEmpty())
        candidates.append(
            systemFallback
        );

    for (
        const QString &candidate :
            candidates
    )
    {
        if (
            !candidate.isEmpty()
            &&
            QFileInfo(candidate)
                .isFile()
        )
        {
            return QFileInfo(candidate)
                .absoluteFilePath();
        }
    }

    return QString();
}

OcrEngine::HomeAreas OcrEngine::homeAreas(
    QString *error
) const
{
    HomeAreas result;

    if (!m_profileManager)
    {
        if (error)
            *error =
                "ProfileManager belum tersedia.";

        return result;
    }

    const ConfigData config =
        m_profileManager
            ->loadConfig();

    const QString resolution =
        normalizedResolution(
            config.resolution
        );

    const QString globalRoot =
        QDir(projectRoot())
            .filePath(
                "data/global"
            );

    const QJsonObject geometryRoot =
        readJsonObject(
            QDir(globalRoot)
                .filePath(
                    "resolution_geometry.json"
                )
        );

    const QJsonObject preset =
        geometryRoot
            .value("presets")
            .toObject()
            .value(resolution)
            .toObject();

    result.gold =
        rectFromArray(
            preset.value(
                "home_gold_area"
            )
        );

    result.elixir =
        rectFromArray(
            preset.value(
                "home_elixir_area"
            )
        );

    if (
        result.gold.isValid()
        &&
        result.elixir.isValid()
    )
    {
        return result;
    }

    // Final Python fallback:
    // config_home.json hanya dipakai untuk kompatibilitas setup lama.
    const QJsonObject legacy =
        readJsonObject(
            QDir(globalRoot)
                .filePath(
                    "config_home.json"
                )
        );

    result.gold =
        rectFromArray(
            legacy.value(
                "gold_area"
            )
        );

    result.elixir =
        rectFromArray(
            legacy.value(
                "elixir_area"
            )
        );

    if (
        result.gold.isValid()
        &&
        result.elixir.isValid()
    )
    {
        return result;
    }

    if (error)
    {
        *error =
            QString(
                "Area Home Gold/Elixir belum valid untuk preset %1. Setup ulang di Tools > Resolution Setup."
            )
            .arg(resolution);
    }

    return HomeAreas();
}

OcrEngine::LootAreas OcrEngine::lootAreas(
    QString *error
) const
{
    LootAreas result;

    if (!m_profileManager)
    {
        if (error)
            *error =
                "ProfileManager belum tersedia.";

        return result;
    }

    const ConfigData config =
        m_profileManager
            ->loadConfig();

    const QString resolution =
        normalizedResolution(
            config.resolution
        );

    const QString globalRoot =
        QDir(projectRoot())
            .filePath(
                "data/global"
            );

    const QJsonObject geometryRoot =
        readJsonObject(
            QDir(globalRoot)
                .filePath(
                    "resolution_geometry.json"
                )
        );

    const QJsonObject preset =
        geometryRoot
            .value("presets")
            .toObject()
            .value(resolution)
            .toObject();

    result.gold =
        rectFromArray(
            preset.value(
                "loot_gold_area"
            )
        );

    result.elixir =
        rectFromArray(
            preset.value(
                "loot_elixir_area"
            )
        );

    if (
        result.gold.isValid()
        &&
        result.elixir.isValid()
    )
    {
        return result;
    }

    // Final Python fallback dari BASE_REGION_LOOT_* yang di-scale
    // ke resolution runtime saat preset custom belum memiliki region loot.
    const QStringList parts =
        resolution.split('x');

    const int width =
        parts.value(0)
            .toInt();

    const int height =
        parts.value(1)
            .toInt();

    const double scaleX =
        width > 0
            ? static_cast<double>(width) / 1920.0
            : 1.0;

    const double scaleY =
        height > 0
            ? static_cast<double>(height) / 1080.0
            : 1.0;

    result.gold =
        QRect(
            qRound(91 * scaleX),
            qRound(145 * scaleY),
            qRound(180 * scaleX),
            qRound(40 * scaleY)
        );

    result.elixir =
        QRect(
            qRound(90 * scaleX),
            qRound(207 * scaleY),
            qRound(180 * scaleX),
            qRound(40 * scaleY)
        );

    if (error)
        error->clear();

    return result;
}

// Resource labels are bright digits with dark outlines. Suppress colored bars and
// scenery before Tesseract sees the image; never cut a fixed percentage off the left.
cv::Mat OcrEngine::processResourceOcr(const cv::Mat &crop) const
{
    if (crop.empty()) return {};
    cv::Mat resized;
    cv::resize(crop, resized, cv::Size(), 3.0, 3.0, cv::INTER_CUBIC);
    std::vector<cv::Mat> channels;
    cv::split(resized, channels);
    cv::Mat low, high, chroma;
    cv::min(channels[0], channels[1], low);
    cv::min(low, channels[2], low);
    cv::max(channels[0], channels[1], high);
    cv::max(high, channels[2], high);
    cv::subtract(high, low, chroma);
    cv::Mat white, neutral, mask;
    cv::threshold(low, white, 165, 255, cv::THRESH_BINARY);
    cv::threshold(chroma, neutral, 70, 255, cv::THRESH_BINARY_INV);
    cv::bitwise_and(white, neutral, mask);

    // If white glyphs are dim, derive a single alternative mask from local contrast.
    // This is image processing, not a second OCR call.
    if (cv::countNonZero(mask) < std::max(8, resized.rows * resized.cols / 200)) {
        cv::Mat gray, contrast;
        cv::cvtColor(resized, gray, cv::COLOR_BGR2GRAY);
        const int kernel = std::max(7, (resized.rows / 3) | 1);
        cv::morphologyEx(gray, contrast, cv::MORPH_TOPHAT,
                         cv::getStructuringElement(cv::MORPH_RECT, cv::Size(kernel, kernel)));
        cv::threshold(contrast, mask, 0, 255, cv::THRESH_BINARY | cv::THRESH_OTSU);
    }

    cv::Mat labels, stats, centers;
    const int count = cv::connectedComponentsWithStats(mask, labels, stats, centers, 8);
    struct Glyph { int id; cv::Rect box; };
    std::vector<Glyph> glyphs;
    for (int i = 1; i < count; ++i) {
        const cv::Rect r(stats.at<int>(i, cv::CC_STAT_LEFT), stats.at<int>(i, cv::CC_STAT_TOP),
                         stats.at<int>(i, cv::CC_STAT_WIDTH), stats.at<int>(i, cv::CC_STAT_HEIGHT));
        if (r.height < std::max(6, mask.rows / 5) || r.height > mask.rows * 0.97 ||
            r.width > r.height * 1.75 || stats.at<int>(i, cv::CC_STAT_AREA) < r.height) continue;
        glyphs.push_back({i, r});
    }
    // Choose the dominant aligned text row, not arbitrary bright pixels in scenery.
    // Width/height and baseline tolerate different digit widths and anti-aliasing.
    std::vector<Glyph> best;
    double bestScore = -1;
    for (const auto &anchor : glyphs) {
        std::vector<Glyph> row;
        double score = 0;
        for (const auto &g : glyphs) {
            if (g.box.height < anchor.box.height * 0.65 || g.box.height > anchor.box.height * 1.45 ||
                std::abs(g.box.br().y - anchor.box.br().y) > std::max(4, anchor.box.height / 4)) continue;
            row.push_back(g);
            score += 1.0 + 0.15 * g.box.height / mask.rows;
        }
        if (score > bestScore) { bestScore = score; best = std::move(row); }
    }
    cv::Mat foreground;
    if (!best.empty()) {
        foreground = cv::Mat::zeros(mask.size(), CV_8UC1);
        // Keep all pixels in the glyph band between the first and last aligned digit,
        // including smaller fragments, but remove unrelated components outside it.
        cv::Rect rowBounds = best.front().box;
        for (const auto &g : best) rowBounds |= g.box;
        const int pad = std::max(2, rowBounds.height / 10);
        rowBounds = cv::Rect(rowBounds.x - pad, rowBounds.y - pad,
                             rowBounds.width + 2 * pad, rowBounds.height + 2 * pad) &
                    cv::Rect(0, 0, mask.cols, mask.rows);
        mask(rowBounds).copyTo(foreground(rowBounds));
    } else {
        // A tightly cropped single digit may touch the ROI border; preserve it.
        foreground = mask;
    }
    std::vector<cv::Point> points;
    cv::findNonZero(foreground, points);
    if (points.empty()) return {};
    cv::Mat output;
    cv::bitwise_not(foreground(cv::boundingRect(points)), output);
    cv::copyMakeBorder(output, output, 18, 18, 18, 18, cv::BORDER_CONSTANT, cv::Scalar(255));
    return output;
}

OcrEngine::OcrReading OcrEngine::runTesseract(
    const cv::Mat &image, const QString &tesseract, int psm, int &calls) const
{
    OcrReading result;
    if (m_stopCheck && m_stopCheck()) { result.error = "OCR dihentikan."; return result; }
    if (image.empty()) { result.error = "Input OCR kosong."; return result; }
    std::vector<uchar> encoded;
    if (!cv::imencode(".png", image, encoded, {cv::IMWRITE_PNG_COMPRESSION, 1})) {
        result.error = "Input OCR gagal diencode."; return result;
    }
    const QByteArray input(reinterpret_cast<const char *>(encoded.data()),
                           static_cast<qsizetype>(encoded.size()));
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    // Do not let two Tesseract processes saturate the host via OpenMP.
    environment.insert("OMP_THREAD_LIMIT", "1");
    const QString tessdata = QDir(QFileInfo(tesseract).absolutePath()).filePath("tessdata");
    if (QDir(tessdata).exists()) environment.insert("TESSDATA_PREFIX", tessdata);
    QProcess process;
    process.setProcessEnvironment(environment);
    ++calls;
    // TSV supplies the recognized text AND its word-level confidence in one pass.
    process.start(tesseract, QStringList{"stdin", "stdout", "--psm", QString::number(psm),
        "--oem", "3", "-c", "tessedit_char_whitelist=0123456789", "-c", "tessedit_create_tsv=1"});
    if (!process.waitForStarted(10000)) {
        result.error = "Tesseract gagal start: " + process.errorString();
        return result;
    }
    // Feed exactly the same PNG bytes via a pipe; no runtime temporary files.
    if (process.write(input) != input.size()) {
        process.kill(); process.waitForFinished(1000);
        result.error = "Gagal mengirim input OCR ke Tesseract.";
        return result;
    }
    process.closeWriteChannel();
    QElapsedTimer timer; timer.start();
    while (process.state() != QProcess::NotRunning && !process.waitForFinished(200)) {
        if ((m_stopCheck && m_stopCheck()) || timer.elapsed() >= 12000) {
            process.kill(); process.waitForFinished(1000);
            result.error = "Tesseract dihentikan atau timeout.";
            return result;
        }
    }
    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
        result.error = QString::fromLocal8Bit(process.readAllStandardError()).trimmed();
        if (result.error.isEmpty()) result.error = QString("Tesseract exit code %1.").arg(process.exitCode());
        return result;
    }
    const auto reading = ResourceConsensus::parseTsv(process.readAllStandardOutput().toStdString());
    result.digits = QString::fromStdString(reading.digits);
    result.confidence = reading.confidence;
    if (result.digits.isEmpty()) result.error = "OCR tidak menemukan angka valid pada satu baris.";
    return result;
}

qint64 OcrEngine::parsedDigits(const QString &text) const
{
    // Zero is legitimate. Blank, overflow and invalid input are not zero.
    return ResourceConsensus::parse(text.toStdString());
}

namespace {
bool writeOcrPng(const QString &path, const cv::Mat &image)
{
    if (image.empty()) return false;
    try {
        std::vector<uchar> bytes;
        if (!cv::imencode(".png", image, bytes, {cv::IMWRITE_PNG_COMPRESSION, 1})) return false;
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
        const auto length = static_cast<qint64>(bytes.size());
        return file.write(reinterpret_cast<const char *>(bytes.data()), length) == length && file.flush();
    } catch (const cv::Exception &) { return false; }
}
}

HomeOcrDebugResult OcrEngine::readSinglePair(bool enemy, bool debug) const
{
    HomeOcrDebugResult result;
    if (!m_visionEngine || !m_profileManager) {
        result.error = "OCR dependency belum tersedia."; return result;
    }
    QString geometryError;
    QRect goldArea, elixirArea;
    if (enemy) { const auto a = lootAreas(&geometryError); goldArea = a.gold; elixirArea = a.elixir; }
    else { const auto a = homeAreas(&geometryError); goldArea = a.gold; elixirArea = a.elixir; }
    if (!goldArea.isValid() || !elixirArea.isValid() || goldArea.intersects(elixirArea)) {
        result.error = geometryError.isEmpty() ? "Area OCR invalid atau tumpang tindih." : geometryError;
        return result;
    }
    QElapsedTimer elapsed; elapsed.start();
    int calls = 0;
    result.tesseractPath = resolveTesseractPath();
    if (result.tesseractPath.isEmpty()) { result.error = "Tesseract tidak ditemukan."; return result; }
    const QString kind = enemy ? "enemy" : "home";
    const auto config = m_profileManager->loadConfig();
    const int port = config.port;
    int goldPsm = 0, elixirPsm = 0;
    // Select segmentation from the cleaned glyph geometry BEFORE recognizing text.
    // Raw-line PSM 13 reads wide game-font strings; PSM 7 handles small numbers.
    const auto choosePsm = [](const cv::Mat &image) {
        return ResourceConsensus::singlePassPsm(image.cols - 36, image.rows - 36);
    };
    OcrReading goldRead, elixirRead;
    const auto diagnostic = [&](const QString &mode) {
        return QString("%1 ADB=%2 mode=%3 frames=%4 tess=%5 elapsed=%6ms | G PSM%7='%8'(%9) E PSM%10='%11'(%12)")
            .arg(kind).arg(port).arg(mode).arg(result.attempts).arg(calls).arg(elapsed.elapsed()).arg(goldPsm)
            .arg(goldRead.digits).arg(goldRead.confidence, 0, 'f', 1)
            .arg(elixirPsm).arg(elixirRead.digits).arg(elixirRead.confidence, 0, 'f', 1);
    };
    const auto fail = [&](const QString &error, const QString &mode = "FAILED") {
        result.diagnostic = diagnostic(mode);
        result.error = error + " " + result.diagnostic;
        return result;
    };
    if (m_stopCheck && m_stopCheck()) return fail("OCR dihentikan.");
    result.attempts = 1;
    QString error;
    const QImage screenshot = m_visionEngine->captureScreenshot(&error);
    if (screenshot.isNull()) return fail(error.isEmpty() ? "Screenshot OCR kosong." : error);
    const QString expectedResolution = normalizedResolution(config.resolution);
    const QString actualResolution = QString("%1x%2").arg(screenshot.width()).arg(screenshot.height());
    if (actualResolution != expectedResolution)
        return fail(QString("Screenshot %1 berbeda dari preset OCR %2.").arg(actualResolution, expectedResolution));
    const QRect bounds(QPoint(0,0), screenshot.size());
    if (!bounds.contains(goldArea) || !bounds.contains(elixirArea)) return fail("Area OCR di luar screenshot.");
    try {
        const cv::Mat goldCrop = qImageToBgr(screenshot.copy(goldArea));
        const cv::Mat elixirCrop = qImageToBgr(screenshot.copy(elixirArea));
        const cv::Mat gold = processResourceOcr(goldCrop);
        const cv::Mat elixir = processResourceOcr(elixirCrop);
        if (debug) {
            const QString prefix = QString("debug_%1_%2_").arg(kind).arg(port);
            writeOcrPng(debugPath(prefix + "gold_crop.png"), goldCrop);
            writeOcrPng(debugPath(prefix + "elixir_crop.png"), elixirCrop);
            // Never leave a stale processed preview after an empty mask.
            for (const QString &name : {QString("gold_processed.png"), QString("elixir_processed.png")})
                QFile::remove(debugPath(prefix + name));
            writeOcrPng(debugPath(prefix + "gold_processed.png"), gold);
            writeOcrPng(debugPath(prefix + "elixir_processed.png"), elixir);
        }
        if (gold.empty() || elixir.empty()) return fail("Input OCR kosong.");
        goldPsm = choosePsm(gold);
        elixirPsm = choosePsm(elixir);
        goldRead = runTesseract(gold, result.tesseractPath, goldPsm, calls);
        if (m_stopCheck && m_stopCheck()) return fail("OCR dihentikan.");
        elixirRead = runTesseract(elixir, result.tesseractPath, elixirPsm, calls);
        if (m_stopCheck && m_stopCheck()) return fail("OCR dihentikan.");
        result.goldRaw = goldRead.digits; result.elixirRaw = elixirRead.digits;
        const qint64 g = parsedDigits(goldRead.digits), e = parsedDigits(elixirRead.digits);
        if (!goldRead.error.isEmpty() || !elixirRead.error.isEmpty() || g < 0 || e < 0)
            return fail(QString("OCR tidak menghasilkan angka: G=%1 E=%2.").arg(goldRead.error, elixirRead.error));
        if (enemy && (ResourceConsensus::exceedsEnemyLootLimit(goldRead.digits.toStdString()) ||
                      ResourceConsensus::exceedsEnemyLootLimit(elixirRead.digits.toStdString())))
            return fail("Enemy loot melewati batas pengaman OCR (50 juta).", "OUT_OF_RANGE");
        // No confidence gate, no target proximity gate, no voting, no recapture.
        result.gold = g; result.elixir = e;
        result.diagnostic = diagnostic("SINGLE");
        return result;
    } catch (const cv::Exception &ex) {
        return fail(QString::fromLocal8Bit(ex.what()));
    }
}

HomeOcrDebugResult OcrEngine::debugHomeResources() const { return readSinglePair(false, true); }
HomeOcrDebugResult OcrEngine::debugEnemyLoot() const { return readSinglePair(true, true); }
HomeResourceResult OcrEngine::readHomeResources() const
{
    const auto pair = readSinglePair(false, false);
    HomeResourceResult result;
    result.gold = pair.gold; result.elixir = pair.elixir;
    result.error = pair.error; result.diagnostic = pair.diagnostic;
    return result;
}
EnemyLootResult OcrEngine::readEnemyLoot() const
{
    const auto pair = readSinglePair(true, false);
    EnemyLootResult result;
    result.gold = pair.gold; result.elixir = pair.elixir;
    result.error = pair.error; result.diagnostic = pair.diagnostic;
    return result;
}
