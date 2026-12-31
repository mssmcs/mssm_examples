#ifndef CA_RULE_RANDOM_BANDS_H
#define CA_RULE_RANDOM_BANDS_H

#include <random>

// Digit key -> band index: 0-9 from '0'..'9' or shifted symbols, 10 from '-'/'_'.
int bandFromDigitKey(int key);

// Legacy pct sampling for a band (band 10 = wild random 1-100).
int samplePctForBand(int band, std::mt19937& rng);

#endif // CA_RULE_RANDOM_BANDS_H
