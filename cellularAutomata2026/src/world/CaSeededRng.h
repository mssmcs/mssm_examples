#ifndef CA_SEEDED_RNG_H
#define CA_SEEDED_RNG_H

#include <cstdint>
#include <random>

class CaSeededRng
{
    std::mt19937_64 engine;

public:
    explicit CaSeededRng(uint64_t seed)
        : engine{seed}
    {
    }

    bool chance(double probability)
    {
        if (probability <= 0.0) {
            return false;
        }
        if (probability >= 1.0) {
            return true;
        }
        std::uniform_real_distribution<double> dist(0.0, 1.0);
        return dist(engine) < probability;
    }

    int uniformInt(int lo, int hiInclusive)
    {
        std::uniform_int_distribution<int> dist(lo, hiInclusive);
        return dist(engine);
    }
};

#endif // CA_SEEDED_RNG_H
