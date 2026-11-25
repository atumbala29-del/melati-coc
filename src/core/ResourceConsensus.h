#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <locale>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace ResourceConsensus {
// Generous bound (999,999,999), not tied to a specific Town Hall capacity.
inline std::int64_t parse(std::string_view digits) {
    if (digits.empty() || digits.size() > 9) return -1;
    std::int64_t value = 0;
    for (char c : digits) {
        if (c < '0' || c > '9') return -1;
        value = value * 10 + (c - '0');
    }
    return value;
}
// Defensive OCR guard, not an official game cap. Reject extreme enemy readings
// before target evaluation; leave Home storage capacity unchanged.
inline constexpr std::int64_t enemyLootSafetyLimit = 50000000;
inline bool exceedsEnemyLootLimit(std::string_view digits) {
    return parse(digits) > enemyLootSafetyLimit;
}
struct TsvReading {
    std::string digits;
    double confidence = -1;
};
// Tesseract TSV has one row per word (level 5). Keep only one line of
// numeric text; if split into words require conventional thousands groups.
inline TsvReading parseTsv(std::string_view tsv) {
    TsvReading out;
    std::string lineId;
    int words = 0;
    while (!tsv.empty()) {
        const auto newline = tsv.find('\n');
        auto row = tsv.substr(0, newline);
        if (newline == std::string_view::npos) tsv = {};
        else tsv.remove_prefix(newline + 1);
        if (!row.empty() && row.back() == '\r') row.remove_suffix(1);
        if (row.empty()) continue;
        std::vector<std::string_view> fields;
        for (int i = 0; i < 11; ++i) {
            const auto tab = row.find('\t');
            if (tab == std::string_view::npos) break;
            fields.push_back(row.substr(0, tab));
            row.remove_prefix(tab + 1);
        }
        if (fields.empty() || fields[0] != "5") continue;
        if (fields.size() != 11 || row.empty() || parse(row) < 0) return {};
        std::string id;
        for (int i = 1; i <= 4; ++i) { id += std::string(fields[i]); id += '/'; }
        if (words && (id != lineId || row.size() != 3 || (words == 1 && out.digits.size() > 3))) return {};
        if (parse(fields[5]) != words + 1) return {};
        lineId = id;
        std::istringstream confStream{std::string(fields[10])};
        confStream.imbue(std::locale::classic());
        double conf = -1;
        if (!(confStream >> conf) || confStream.peek() != std::char_traits<char>::eof() ||
            !std::isfinite(conf) || conf < 0 || conf > 100) return {};
        out.confidence = words ? std::min(out.confidence, conf) : conf;
        out.digits += std::string(row);
        ++words;
    }
    if (parse(out.digits) < 0) return {};
    return out;
}
// One segmentation mode per cleaned image, selected before OCR. The dimensions
// here exclude the 18-pixel border on each side. Narrow labels may contain zero.
inline int singlePassPsm(int contentWidth, int contentHeight) {
    return contentWidth > 2 * std::max(1, contentHeight) ? 13 : 7;
}
}
