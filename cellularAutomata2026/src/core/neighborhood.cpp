#include "neighborhood.h"

uint32_t packNeighborhood(const Neighborhood& n, int base)
{
    uint32_t m = 1;
    uint32_t out = 0;
    for (int i = 0; i < 9; i++) {
        out += static_cast<uint32_t>(m * n[i]);
        m *= static_cast<uint32_t>(base);
    }
    return out;
}

void unpackNeighborhood(uint32_t packed, int base, Neighborhood& n)
{
    for (int i = 0; i < 9; i++) {
        n[i] = static_cast<int>(packed % base);
        packed /= base;
    }
}
