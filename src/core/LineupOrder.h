#pragma once

namespace LineupOrder
{
// The insertion boundary is measured before the source row is removed.
// boundary==count denotes a drop after the last row.
constexpr int targetForInsertion(int source, int boundary, int count)
{
    if (count <= 0 || source < 0 || source >= count || boundary < 0 || boundary > count)
        return -1;
    return boundary > source ? boundary - 1 : boundary;
}
}
