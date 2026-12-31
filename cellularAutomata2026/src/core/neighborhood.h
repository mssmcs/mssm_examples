#ifndef NEIGHBORHOOD_H
#define NEIGHBORHOOD_H

#include <array>
#include <cstdint>

using Neighborhood = std::array<int, 9>;

uint32_t packNeighborhood(const Neighborhood& n, int base);
void unpackNeighborhood(uint32_t packed, int base, Neighborhood& n);

#endif // NEIGHBORHOOD_H
