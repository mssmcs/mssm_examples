#include "LifeRuleTable.h"

#include "neighborhood.h"

#include <array>

namespace {

int countLiveNeighbors(const Neighborhood& n)
{
    int count = 0;
    for (int i = 0; i < 9; i++) {
        if (i != 4 && n[i]) {
            count++;
        }
    }
    return count;
}

} // namespace

ConwayRuleSet::ConwayRuleSet()
{
    table.resize(512);
    for (uint32_t i = 0; i < 512; i++) {
        Neighborhood n{};
        unpackNeighborhood(i, 2, n);
        const int alive = n[4];
        const int neighbors = countLiveNeighbors(n);
        if (alive) {
            table[i] = (neighbors == 2 || neighbors == 3) ? 1 : 0;
        }
        else {
            table[i] = (neighbors == 3) ? 1 : 0;
        }
    }
}

char ConwayRuleSet::apply(uint32_t encodedNeighbors) const
{
    return table[encodedNeighbors];
}
