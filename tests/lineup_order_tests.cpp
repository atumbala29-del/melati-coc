#include "../src/core/LineupOrder.h"
#include <algorithm>
#include <cassert>
#include <iostream>
#include <numeric>
#include <vector>

int main()
{
    using LineupOrder::targetForInsertion;
    assert(targetForInsertion(0, 0, 0) == -1);
    assert(targetForInsertion(-1, 0, 3) == -1);
    assert(targetForInsertion(3, 0, 3) == -1);
    assert(targetForInsertion(0, -1, 3) == -1);
    assert(targetForInsertion(0, 4, 3) == -1);
    int cases = 0;
    for (int count = 1; count <= 64; ++count) {
        for (int source = 0; source < count; ++source) {
            for (int boundary = 0; boundary <= count; ++boundary) {
                const int target = targetForInsertion(source, boundary, count);
                assert(target >= 0 && target < count);
                std::vector<int> rows(count);
                std::iota(rows.begin(), rows.end(), 0);
                if (source < target)
                    std::rotate(rows.begin() + source, rows.begin() + source + 1, rows.begin() + target + 1);
                else if (target < source)
                    std::rotate(rows.begin() + target, rows.begin() + source, rows.begin() + source + 1);
                std::vector<int> expected;
                for (int i = 0; i <= count; ++i) {
                    if (i == boundary) expected.push_back(source);
                    if (i < count && i != source) expected.push_back(i);
                }
                assert(rows == expected);
                ++cases;
            }
        }
    }
    std::cout << "PASS: " << cases << " source/insertion combinations, including no-op, first, last and invalid bounds\n";
}
