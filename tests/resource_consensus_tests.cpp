#include "../src/core/ResourceConsensus.h"
#include <cassert>
#include <iostream>
#include <iterator>
int main(int argc, char **) {
    using namespace ResourceConsensus;
    if (argc > 1) {
        const std::string input{std::istreambuf_iterator<char>(std::cin), {}};
        const auto r = parseTsv(input);
        if (r.digits.empty()) return 1;
        std::cout << r.digits << " " << r.confidence << "\n";
        return 0;
    }
    assert(parse("0") == 0);
    assert(parse("000000") == 0);
    assert(parse("12504367") == 12504367);
    assert(parse("999999999") == 999999999);
    for (auto text : {"", "abc", "1\n200", "1,000", "1 000", "1000000000", "-1", "1O0"}) assert(parse(text) == -1);
    assert(!exceedsEnemyLootLimit("50000000"));
    assert(exceedsEnemyLootLimit("50000001"));
    assert(exceedsEnemyLootLimit("875531554"));
    assert(exceedsEnemyLootLimit("78065722"));
    assert(!exceedsEnemyLootLimit("2500000"));
    assert(!exceedsEnemyLootLimit("")); // invalid is handled independently by parse()
    const std::string header = "level\tpage_num\tblock_num\tpar_num\tline_num\tword_num\tleft\ttop\twidth\theight\tconf\ttext\n";
    const std::string row = "5\t1\t1\t1\t1\t1\t0\t0\t100\t50\t96.5\t12500000\r\n";
    auto r = parseTsv(header + row);
    assert(r.digits == "12500000" && r.confidence == 96.5);
    auto grouped = parseTsv(header + "5\t1\t1\t1\t1\t1\t0\t0\t10\t10\t99\t12\n5\t1\t1\t1\t1\t2\t12\t0\t20\t10\t93.5\t500\n");
    assert(grouped.digits == "12500" && grouped.confidence == 93.5);
    assert(parseTsv(header + row + "5\t1\t1\t1\t2\t1\t0\t0\t1\t1\t96\t123\n").digits.empty());
    assert(parseTsv(header + "5\t1\t1\t1\t1\t1\t0\t0\t1\t1\t95\tABC\n").digits.empty());
    assert(parseTsv(header + "5\t1\t1\t1\t1\t1\t0\t0\t1\t1\tnan\t100\n").digits.empty());
    assert(parseTsv(header).digits.empty());
    assert(singlePassPsm(380, 47) == 13);
    assert(singlePassPsm(23, 40) == 7);
    assert(singlePassPsm(80, 40) == 7);
    assert(singlePassPsm(81, 40) == 13);
    // Zero and even 0% confidence may be recognized correctly; confidence is diagnostic only.
    auto zeroConfidence = parseTsv(header + "5\t1\t1\t1\t1\t1\t0\t0\t10\t10\t0\t19000000\n");
    assert(zeroConfidence.digits == "19000000" && zeroConfidence.confidence == 0);
    auto zero = parseTsv(header + "5\t1\t1\t1\t1\t1\t0\t0\t10\t10\t0\t0\n");
    assert(zero.digits == "0" && parse(zero.digits) == 0);
    std::cout << "PASS: TSV parser, diagnostic confidence, zero, bounds, single-pass PSM selection\n";
}
