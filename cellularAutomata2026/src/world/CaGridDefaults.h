#ifndef CA_GRID_DEFAULTS_H
#define CA_GRID_DEFAULTS_H

// Life symmetric stamps are odd-sized (9x9) and center on a cell; worlds should be odd too.
constexpr int kDefaultLifeGridSize = 199;

// Block44 symmetric stamps are even-sized (10x10) and center on a grid intersection; worlds should be even.
constexpr int kDefaultBlock44GridSize = 200;

inline int oddDimension(int value, int fallback = kDefaultLifeGridSize)
{
    if (value <= 0) {
        return fallback;
    }
    return (value % 2 == 1) ? value : value - 1;
}

inline int evenDimension(int value, int fallback = kDefaultBlock44GridSize)
{
    if (value <= 0) {
        return fallback;
    }
    return (value % 2 == 0) ? value : value - 1;
}

#endif // CA_GRID_DEFAULTS_H
