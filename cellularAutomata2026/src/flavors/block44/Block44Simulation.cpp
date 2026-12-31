#include "Block44Simulation.h"

#include "CaRuleRandomBands.h"
#include "CaWorldInit.h"
#include "rand.h"

#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <random>

namespace {

int clampInt(int value, int lo, int hi)
{
    return std::max(lo, std::min(value, hi));
}

void randomizeSymRuleWithPct(std::vector<uint32_t>& symRule,
                             const std::vector<int>& orbitSize,
                             int pct)
{
    const int referencePct = 15;
    const int scaleNumerator = clampInt(pct, 1, 99);

    const int orbit1FullPct = clampInt((5 * scaleNumerator) / referencePct, 1, 50);
    int orbit2FullPct = clampInt((1 * scaleNumerator) / referencePct, 0, 10);
    int orbit2DiagPct = clampInt((15 * scaleNumerator) / referencePct, 1, 49);
    const int orbit4BitPct = clampInt((15 * scaleNumerator) / referencePct, 1, 50);

    if (orbit2FullPct + 2 * orbit2DiagPct > 100) {
        orbit2DiagPct = (100 - orbit2FullPct) / 2;
    }

    for (int i = 0; i < static_cast<int>(symRule.size()); ++i) {
        switch (orbitSize[static_cast<size_t>(i)]) {
        case 1:
            symRule[static_cast<size_t>(i)] = randomTrue(orbit1FullPct / 100.0) ? 0xFu : 0x0u;
            break;

        case 2: {
            const int r = randomInt(0, 99);

            if (r < 100 - (orbit2FullPct + 2 * orbit2DiagPct)) {
                symRule[static_cast<size_t>(i)] = 0x0u;
            }
            else if (r < 100 - (orbit2FullPct + orbit2DiagPct)) {
                symRule[static_cast<size_t>(i)] = 0x6u;
            }
            else if (r < 100 - orbit2FullPct) {
                symRule[static_cast<size_t>(i)] = 0x9u;
            }
            else {
                symRule[static_cast<size_t>(i)] = 0xFu;
            }
            break;
        }

        case 4:
            symRule[static_cast<size_t>(i)] = 0;
            if (randomTrue(orbit4BitPct / 100.0)) {
                symRule[static_cast<size_t>(i)] |= 0x8u;
            }
            if (randomTrue(orbit4BitPct / 100.0)) {
                symRule[static_cast<size_t>(i)] |= 0x4u;
            }
            if (randomTrue(orbit4BitPct / 100.0)) {
                symRule[static_cast<size_t>(i)] |= 0x2u;
            }
            if (randomTrue(orbit4BitPct / 100.0)) {
                symRule[static_cast<size_t>(i)] |= 0x1u;
            }
            break;

        default:
            symRule[static_cast<size_t>(i)] = 0;
            break;
        }
    }
}

uint32_t rot2x2_1(uint32_t v)
{
    return ((v & 0x8u) >> 1) |
           ((v & 0x4u) >> 2) |
           ((v & 0x2u) << 2) |
           ((v & 0x1u) << 1);
}

uint32_t rot2x2_2(uint32_t v)
{
    return ((v & 0x8u) >> 3) |
           ((v & 0x4u) >> 1) |
           ((v & 0x2u) << 1) |
           ((v & 0x1u) << 3);
}

uint32_t rot2x2_3(uint32_t v)
{
    return ((v & 0x8u) >> 2) |
           ((v & 0x4u) << 1) |
           ((v & 0x2u) >> 1) |
           ((v & 0x1u) << 2);
}

} // namespace

uint32_t rot4x4CW(uint32_t x)
{
    return ((x & (1 << 0xF)) >> 3 ) |
           ((x & (1 << 0xE)) >> 6 ) |
           ((x & (1 << 0xD)) >> 9 ) |
           ((x & (1 << 0xC)) >> 12) |
           ((x & (1 << 0xB)) << 2 ) |
           ((x & (1 << 0xA)) >> 1 ) |
           ((x & (1 << 0x9)) >> 4 ) |
           ((x & (1 << 0x8)) >> 7 ) |
           ((x & (1 << 0x7)) << 7 ) |
           ((x & (1 << 0x6)) << 4 ) |
           ((x & (1 << 0x5)) << 1 ) |
           ((x & (1 << 0x4)) >> 2 ) |
           ((x & (1 << 0x3)) << 12) |
           ((x & (1 << 0x2)) << 9 ) |
           ((x & (1 << 0x1)) << 6 ) |
           ((x & (1 << 0x0)) << 3 );
}

Block44Simulation::Block44Simulation(int width, int height)
    : world{width, height, 0}
    , next{width, height, 0}
{
    assert(width % 2 == 0);
    assert(height % 2 == 0);

    rule.resize(0x10000);
    buildSymmetryMap();
}

void Block44Simulation::buildSymmetryMap()
{
    symmetryMap.assign(rule.size(), static_cast<int>(UINT32_MAX));
    rMap.resize(rule.size());
    orbitSize.clear();

    int nextId = 0;

    for (uint32_t i = 0; i < rule.size(); i++) {
        if (symmetryMap[i] != static_cast<int>(UINT32_MAX)) {
            continue;
        }

        uint32_t r[4];
        r[0] = i;
        r[1] = rot4x4CW(r[0]);
        r[2] = rot4x4CW(r[1]);
        r[3] = rot4x4CW(r[2]);

        int size = 4;
        if (r[1] == r[0]) {
            size = 1;
        }
        else if (r[2] == r[0]) {
            size = 2;
        }

        orbitSize.push_back(size);

        for (int rot = 0; rot < 4; ++rot) {
            if (symmetryMap[r[rot]] == static_cast<int>(UINT32_MAX)) {
                symmetryMap[r[rot]] = nextId;
                rMap[r[rot]] = rot;
            }
        }

        nextId++;
    }

    symRule.resize(nextId);
}

int Block44Simulation::expectedSymRuleSize()
{
    Block44Simulation probe(4, 4);
    return static_cast<int>(probe.symRule.size());
}

bool Block44Simulation::applySymRule(const std::vector<uint32_t>& symRuleIn)
{
    if (static_cast<int>(symRuleIn.size()) != static_cast<int>(symRule.size())) {
        return false;
    }
    symRule = symRuleIn;
    return true;
}

void Block44Simulation::randomizeRulesWithPct(int pct)
{
    randomizeSymRuleWithPct(symRule, orbitSize, pct);
}

void Block44Simulation::randomizeRules()
{
    randomizeRulesForBand(10, true);
}

void Block44Simulation::randomizeRulesForBand(int band, bool /*symmetric*/)
{
    std::random_device rd;
    std::mt19937 rng((static_cast<uint64_t>(rd()) << 32) ^ static_cast<uint64_t>(rd()));
    randomizeRulesWithPct(samplePctForBand(band, rng));
}

uint64_t Block44Simulation::ephemeralSeed()
{
    std::random_device rd;
    return (static_cast<uint64_t>(rd()) << 32) ^ static_cast<uint64_t>(rd());
}

void Block44Simulation::resizeGrid(int widthIn, int heightIn)
{
    assert(widthIn % 2 == 0);
    assert(heightIn % 2 == 0);
    world.resize(widthIn, heightIn, 0);
    next.resize(widthIn, heightIn, 0);
}

void Block44Simulation::applyWorldInit(const CaWorldInit& init)
{
    ::applyWorldInit(world, init);
}

void Block44Simulation::randomizeWorld()
{
    const uint64_t seed = ephemeralSeed();
    CaWorldInit init = makeDefaultRandomRect(width(), height(), seed);
    init.rectWidth = 20;
    init.rectHeight = 20;
    init.pctLive = 0.20;
    applyWorldInit(init);
}

uint32_t Block44Simulation::applyRule(uint32_t n) const
{
    const int idx = symmetryMap[n];
    const uint32_t v = symRule[idx];
    switch (rMap[n]) {
    case 0:
        return v;
    case 1:
        return rot2x2_1(v);
    case 2:
        return rot2x2_2(v);
    case 3:
        return rot2x2_3(v);
    default:
        return 0;
    }
}

void Block44Simulation::step()
{
    const int w = world.width();
    const int h = world.height();

    // Toroidal mode uses wrapped indices (x-1, y-1) via the xidx/yidx carry trick.
    // Non-toroidal must use actual (x-1, y-1) so out-of-bounds reads stay dead.
    int xidx = w - 1;

    for (int x = 0; x < w; x += 2) {
        int yidx = h - 1;

        for (int y = 0; y < h; y += 2) {
            const int sampleX = toroidalWorld ? xidx : (x - 1);
            const int sampleY = toroidalWorld ? yidx : (y - 1);
            const uint32_t n = world.get4x4AsBits(sampleX, sampleY, toroidalWorld);
            const uint32_t nn = applyRule(n);

            next.set(x,     y,     nn & 0x8 ? 1 : 0);
            next.set(x + 1, y,     nn & 0x4 ? 1 : 0);
            next.set(x,     y + 1, nn & 0x2 ? 1 : 0);
            next.set(x + 1, y + 1, nn & 0x1 ? 1 : 0);

            if (toroidalWorld) {
                yidx = y + 1;
            }
        }

        if (toroidalWorld) {
            xidx = x + 1;
        }
    }

    world = next;
}

void Block44Simulation::fillColors(mssm::Color* pixels, int pixelCount) const
{
    const int w = width();
    const int h = height();
    if (pixelCount < w * h) {
        return;
    }

    const mssm::Color alive{220, 220, 255};
    const mssm::Color dead{16, 16, 32};

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            pixels[y * w + x] = world.get(x, y) ? alive : dead;
        }
    }
}

void Block44Simulation::captureCells(std::vector<char>& out) const
{
    out = world.cells();
}

void Block44Simulation::restoreCells(const std::vector<char>& cells)
{
    if (static_cast<int>(cells.size()) == world.width() * world.height()) {
        world.cells() = cells;
    }
}
