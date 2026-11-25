#include "WorkerReader.h"
#include "AssetLibrary.h"
#include "VisionEngine.h"
#include "OcrEngine.h"
#include <QDir>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QMap>
#include <QProcess>
#include <QProcessEnvironment>
#include <QTemporaryDir>
#include <opencv2/imgproc.hpp>
#include <opencv2/imgcodecs.hpp>
#include <algorithm>
#include <limits>

namespace {
struct OcrReading {
    QString text;
    double confidence = -1.0;
    QString error;
};

OcrReading readText(const QString &exe, const QString &path, int mode,
                    const std::function<bool()> &stop)
{
    OcrReading output;
    if (stop && stop()) { output.error = "Dihentikan."; return output; }
    QProcess process;
    auto env = QProcessEnvironment::systemEnvironment();
    const auto tessdata = QDir(QFileInfo(exe).absolutePath()).filePath("tessdata");
    if (QDir(tessdata).exists()) env.insert("TESSDATA_PREFIX", tessdata);
    process.setProcessEnvironment(env);
    process.start(exe, {path, "stdout", "--psm", QString::number(mode), "--oem", "3",
                        "-c", "tessedit_char_whitelist=0123456789/", "tsv"});
    if (!process.waitForStarted(1500)) {
        output.error = "OCR penghitung gagal start.";
        return output;
    }
    QElapsedTimer timer; timer.start();
    while (!process.waitForFinished(50)) {
        if ((stop && stop()) || timer.elapsed() > 4000) {
            process.kill();
            process.waitForFinished(1000);
            output.error = "OCR penghitung dihentikan/timeout.";
            return output;
        }
    }
    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
        output.error = "OCR penghitung gagal.";
        return output;
    }

    QStringList words;
    double minConfidence = std::numeric_limits<double>::infinity();
    for (const auto &line : QString::fromUtf8(process.readAllStandardOutput()).split('\n')) {
        const auto cols = line.split('\t');
        if (cols.size() < 12 || cols[0] != "5" || cols[11].trimmed().isEmpty()) continue;
        bool numeric = false;
        const double confidence = cols[10].toDouble(&numeric);
        if (!numeric) continue;
        words << cols.mid(11).join(" ").trimmed();
        minConfidence = std::min(minConfidence, confidence);
    }
    output.text = words.join(" ").trimmed();
    if (!words.isEmpty()) output.confidence = minConfidence;
    return output;
}

bool saveInput(const cv::Mat &gray, const QString &path, bool addBorder)
{
    if (gray.empty()) return false;
    cv::Mat output;
    if (addBorder) {
        cv::copyMakeBorder(gray, output, 10, 10, 10, 10,
                           cv::BORDER_CONSTANT, cv::Scalar(255));
    } else {
        output = gray;
    }
    QImage image(output.data, output.cols, output.rows,
                 static_cast<int>(output.step), QImage::Format_Grayscale8);
    return image.save(path);
}
} // namespace

WorkerCount WorkerReader::readCounterCrop(const QImage &crop, const QString &exe,
                                          const std::function<bool()> &stop)
{
    WorkerCount bad;
    if (crop.isNull() || crop.width() < 4 || crop.height() < 4) {
        bad.error = "Area angka pekerja kosong.";
        return bad;
    }
    if (exe.isEmpty()) { bad.error = "Tesseract belum tersedia."; return bad; }
    QTemporaryDir tmp;
    if (!tmp.isValid()) { bad.error = "Folder sementara OCR gagal dibuat."; return bad; }

    const QImage base = crop.convertToFormat(QImage::Format_Grayscale8);
    cv::Mat gray(base.height(), base.width(), CV_8UC1,
                 const_cast<uchar *>(base.constBits()), base.bytesPerLine());
    cv::Mat enlarged;
    cv::resize(gray, enlarged, {}, 4, 4, cv::INTER_CUBIC);
    cv::Mat inverted;
    cv::bitwise_not(enlarged, inverted);
    cv::Mat binary;
    cv::threshold(enlarged, binary, 0, 255, cv::THRESH_BINARY | cv::THRESH_OTSU);
    // Neither a light nor a dark counter is assumed. Tesseract handles
    // both, and the polarity-inverted image is an independent fallback.
    std::vector<cv::Point> ink;
    cv::findNonZero(binary < 128, ink);
    if (ink.empty()) { bad.error = "Penghitung kosong."; return bad; }
    const auto bounds = cv::boundingRect(ink);

    struct Candidate { cv::Mat image; bool border; int psm; };
    const Candidate candidates[] = {
        {enlarged, false, 7},
        {enlarged, true, 7},
        {enlarged, true, 8},
        {inverted, false, 7},
        {binary(bounds).clone(), true, 7}
    };
    QMap<QString, int> votes;
    QMap<QString, WorkerCount> readings;
    QStringList observations;
    for (int i = 0; i < 5; ++i) {
        if (stop && stop()) { bad.error = "Dihentikan."; return bad; }
        const auto path = tmp.filePath(QString::number(i) + ".png");
        if (!saveInput(candidates[i].image, path, candidates[i].border)) {
            bad.error = "Gambar sementara OCR gagal disimpan.";
            return bad;
        }
        const auto ocr = readText(exe, path, candidates[i].psm, stop);
        if (!ocr.error.isEmpty()) { bad.error = ocr.error; return bad; }
        observations << QString("%1 (skor %2/100)").arg(ocr.text.isEmpty()?"?":ocr.text)
                        .arg(ocr.confidence, 0, 'f', 0);
        // Independent variants must agree on a complete slash-separated
        // fraction. Never upgrade from a single plausible or low score.
        if (ocr.confidence < 50.0) continue;
        const auto count = AutomationConfig::parseWorkerCount(ocr.text);
        if (!count.valid()) continue;
        const auto key = QString("%1/%2").arg(count.available).arg(count.total);
        ++votes[key];
        readings[key] = count;
    }
    if (votes.size() == 1 && votes.constBegin().value() >= 2)
        return readings.value(votes.constBegin().key());
    bad.error = "OCR penghitung tidak meyakinkan: " + observations.join(" | ")
        + ". Crop hanya angka tersedia/total tanpa bingkai.";
    return bad;
}

WorkerCount WorkerReader::read(const QJsonObject &counter, const QImage &screen,
                               AssetLibrary *assets, VisionEngine *vision,
                               OcrEngine *ocr, const std::function<bool()> &stop)
{
    WorkerCount result;
    if (screen.isNull() || !assets || !vision || !ocr) {
        result.error = "Layar/OCR penghitung belum tersedia.";
        return result;
    }
    const auto id = counter.value("asset_id").toString().trimmed();
    if (id.isEmpty()) {
        result.error = "Aset indikator pekerja belum dipilih di profil.";
        return result;
    }
    const auto *asset = assets->findById(id);
    if (!asset) {
        result.error = "Aset indikator pekerja tidak ditemukan di library.";
        return result;
    }
    if (!asset->enabled) {
        result.error = "Aset indikator pekerja nonaktif.";
        return result;
    }
    QString error;
    const auto anchor = vision->detectAssetOnImage(id, screen, &error);
    if (!anchor.found) {
        result.error = "Indikator pekerja tidak ditemukan.";
        return result;
    }
    const auto rect = AutomationConfig::counterRect(counter, {anchor.x, anchor.y}, screen.size());
    if (rect.isEmpty()) {
        result.error = "Area angka pekerja belum diset atau di luar layar.";
        return result;
    }
    return readCounterCrop(screen.copy(rect), ocr->resolveTesseractPath(), stop);
}
