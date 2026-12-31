#ifndef GRID_H
#define GRID_H

#include <algorithm>
#include <functional>
#include <vector>

#include "neighborhood.h"

template <typename T>
constexpr T posMod(T n, T m)
{
    return (n % m + m) % m;
}

template<typename T>
class Grid
{
private:
    int            _width;
    int            _height;
    std::vector<T> _cells;
public:
    Grid(int width, int height, T defaultValue);
    void resize(int width, int height, T defaultValue);
    void setAll(T value);
    void setAll(std::function<T(int,int)> setter);
    constexpr T get(int x, int y) const { return _cells[y*_width + x]; }
    void set(int x, int y, const T &value) { _cells[y*_width + x] = value; }
    void setWrapped(int x, int y, T value) { _cells[wrapY(y)*_width + wrapX(x)] = value; }
    void setSafe(int x, int y, T value) { if (isValidPos(x,y)) { _cells[y*_width + x] = value; }; }
    void inc(int x, int y)                 { _cells[y*_width + x]++; }
    Grid &operator=(const Grid& other);
    constexpr int width() const { return _width; }
    constexpr int height() const { return _height; }
    constexpr bool isValidPos(int x, int y) const { return x >= 0 && x < _width && y >= 0 && y < _height; }
    bool allAre(T value) const;
    constexpr int wrapX(int x) const { return posMod(x, _width); }
    constexpr int wrapY(int y) const { return posMod(y, _height); }
    constexpr T getWrapped(int x, int y) const { return _cells[wrapY(y)*_width + wrapX(x)]; }
    constexpr T getWithDefault(int x, int y, T defaultValue = {}) const { return isValidPos(x,y) ? get(x,y) : defaultValue; }
    Neighborhood getNeighborhood(int x, int y, bool toroidal);
    void getNeighborhood(Neighborhood& n, int x, int y, bool toroidal);
    Neighborhood getNeighborhood(int x, int y, bool toroidal) const;
    void getNeighborhood(Neighborhood& n, int x, int y, bool toroidal) const;
    uint32_t getRun4AsBits(int x, int y, bool toroidal = true) const;
    uint32_t get4x4AsBits(int x, int y, bool toroidal = true) const;
    const std::vector<T>& cells() const { return _cells; }
    std::vector<T>& cells() { return _cells; }
};

template<typename T>
void Grid<T>::getNeighborhood(Neighborhood& n, int x, int y, bool toroidal) const
{
    if (x == 0 || y == 0 || x == _width-1 || y == _height-1) {
        if (toroidal) {
            n[0] = getWrapped(x-1,y-1);
            n[1] = getWrapped(x,  y-1);
            n[2] = getWrapped(x+1,y-1);
            n[3] = getWrapped(x-1,y)  ;
            n[4] = getWrapped(x,  y)  ;
            n[5] = getWrapped(x+1,y)  ;
            n[6] = getWrapped(x-1,y+1);
            n[7] = getWrapped(x,  y+1);
            n[8] = getWrapped(x+1,y+1);
        }
        else {
            n[0] = getWithDefault(x-1,y-1);
            n[1] = getWithDefault(x,  y-1);
            n[2] = getWithDefault(x+1,y-1);
            n[3] = getWithDefault(x-1,y)  ;
            n[4] = getWithDefault(x,  y)  ;
            n[5] = getWithDefault(x+1,y)  ;
            n[6] = getWithDefault(x-1,y+1);
            n[7] = getWithDefault(x,  y+1);
            n[8] = getWithDefault(x+1,y+1);
        }
    }
    else {
        n[0] = get(x-1,y-1);
        n[1] = get(x,  y-1);
        n[2] = get(x+1,y-1);
        n[3] = get(x-1,y)  ;
        n[4] = get(x,  y)  ;
        n[5] = get(x+1,y)  ;
        n[6] = get(x-1,y+1);
        n[7] = get(x,  y+1);
        n[8] = get(x+1,y+1);
    }
}

template<typename T>
void Grid<T>::getNeighborhood(Neighborhood& n, int x, int y, bool toroidal)
{
    if (x == 0 || y == 0 || x == _width-1 || y == _height-1) {
        if (toroidal) {
            n[0] = getWrapped(x-1,y-1);
            n[1] = getWrapped(x,  y-1);
            n[2] = getWrapped(x+1,y-1);
            n[3] = getWrapped(x-1,y)  ;
            n[4] = getWrapped(x,  y)  ;
            n[5] = getWrapped(x+1,y)  ;
            n[6] = getWrapped(x-1,y+1);
            n[7] = getWrapped(x,  y+1);
            n[8] = getWrapped(x+1,y+1);
        }
        else {
            n[0] = getWithDefault(x-1,y-1);
            n[1] = getWithDefault(x,  y-1);
            n[2] = getWithDefault(x+1,y-1);
            n[3] = getWithDefault(x-1,y)  ;
            n[4] = getWithDefault(x,  y)  ;
            n[5] = getWithDefault(x+1,y)  ;
            n[6] = getWithDefault(x-1,y+1);
            n[7] = getWithDefault(x,  y+1);
            n[8] = getWithDefault(x+1,y+1);
        }
    }
    else {
        n[0] = get(x-1,y-1);
        n[1] = get(x,  y-1);
        n[2] = get(x+1,y-1);
        n[3] = get(x-1,y)  ;
        n[4] = get(x,  y)  ;
        n[5] = get(x+1,y)  ;
        n[6] = get(x-1,y+1);
        n[7] = get(x,  y+1);
        n[8] = get(x+1,y+1);
    }
}

template<typename T>
uint32_t Grid<T>::getRun4AsBits(int x, int y, bool toroidal) const
{
    uint32_t res = 0;

    if (toroidal && x <= _width - 4) {
        const int idx = y * _width + x;

        res |= (_cells[idx]     & 1) << 3;
        res |= (_cells[idx + 1] & 1) << 2;
        res |= (_cells[idx + 2] & 1) << 1;
        res |= (_cells[idx + 3] & 1);
    }
    else if (toroidal) {
        int row = y * _width;

        res |= (_cells[row + x] & 1) << 3;
        x = (x + 1) % _width;

        res |= (_cells[row + x] & 1) << 2;
        x = (x + 1) % _width;

        res |= (_cells[row + x] & 1) << 1;
        x = (x + 1) % _width;

        res |= (_cells[row + x] & 1);
    }
    else {
        for (int i = 0; i < 4; ++i) {
            const T value = getWithDefault(x + i, y, T{});
            res |= (value & 1) << (3 - i);
        }
    }

    return res;
}

template<typename T>
uint32_t Grid<T>::get4x4AsBits(int x, int y, bool toroidal) const
{
    if (!toroidal) {
        uint32_t res = 0;
        for (int row = 0; row < 4; ++row) {
            res |= getRun4AsBits(x, y + row, false) << (12 - 4 * row);
        }
        return res;
    }

    uint32_t res = 0;

    if (y <= _height - 4) {
        res |= getRun4AsBits(x, y,     true) << 12;
        res |= getRun4AsBits(x, y + 1, true) << 8;
        res |= getRun4AsBits(x, y + 2, true) << 4;
        res |= getRun4AsBits(x, y + 3, true);
    } else {
        res |= getRun4AsBits(x, y, true) << 12;

        if (++y == _height) y = 0;
        res |= getRun4AsBits(x, y, true) << 8;

        if (++y == _height) y = 0;
        res |= getRun4AsBits(x, y, true) << 4;

        if (++y == _height) y = 0;
        res |= getRun4AsBits(x, y, true);
    }

    return res;
}

template<typename T>
Neighborhood Grid<T>::getNeighborhood(int x, int y, bool toroidal) const
{
    Neighborhood n;
    getNeighborhood(n, x, y, toroidal);
    return n;
}

template<typename T>
Neighborhood Grid<T>::getNeighborhood(int x, int y, bool toroidal)
{
    Neighborhood n;
    getNeighborhood(n, x, y, toroidal);
    return n;
}

template<typename T>
void Grid<T>::setAll(T value)
{
    for (auto& c : _cells) {
        c = value;
    }
}

template <typename T>
Grid<T>::Grid(int width, int height, T defaultValue) : _cells(height * width, defaultValue)
{
    _width = width;
    _height = height;
}

template <typename T>
void Grid<T>::resize(int width, int height, T defaultValue)
{
    _cells.clear();
    _cells.resize(height * width, defaultValue);
    _width = width;
    _height = height;
}

template <typename T>
Grid<T> &Grid<T>::operator=(const Grid<T>& other)
{
    _width  = other._width;
    _height = other._height;
    _cells  = other._cells;
    return *this;
}

template<typename T>
bool Grid<T>::allAre(T value) const
{
    return std::all_of(_cells.begin(), _cells.end(), [&value](T v) { return v == value; });
}

template<typename T>
void Grid<T>::setAll(std::function<T (int, int)> setter)
{
    for (int i = 0; i < static_cast<int>(_cells.size()); i++) {
        _cells[i] = setter(i%_width, i/_width);
    }
}

#endif // GRID_H
