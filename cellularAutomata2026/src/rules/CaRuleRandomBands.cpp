#include "CaRuleRandomBands.h"

int bandFromDigitKey(int key)
{
    if (key >= '0' && key <= '9') {
        return key - '0';
    }

    switch (key) {
    case ')':
        return 0;
    case '!':
        return 1;
    case '@':
        return 2;
    case '#':
        return 3;
    case '$':
        return 4;
    case '%':
        return 5;
    case '^':
        return 6;
    case '&':
        return 7;
    case '*':
        return 8;
    case '(':
        return 9;
    case '-':
    case '_':
        return 10;
    default:
        return -1;
    }
}

int samplePctForBand(int band, std::mt19937& rng)
{
    if (band == 10) {
        std::uniform_int_distribution<int> lo(1, 50);
        std::uniform_int_distribution<int> hi(0, 50);
        return lo(rng) + hi(rng);
    }

    if (band == 0) {
        std::uniform_int_distribution<int> d(1, 9);
        return d(rng);
    }

    if (band >= 1 && band <= 9) {
        std::uniform_int_distribution<int> offset(0, 9);
        return band * 10 + offset(rng);
    }

    std::uniform_int_distribution<int> fallback(1, 99);
    return fallback(rng);
}
