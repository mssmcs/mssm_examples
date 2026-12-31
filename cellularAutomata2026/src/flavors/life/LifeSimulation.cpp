#include "LifeSimulation.h"

#include <cassert>

#include "CaRuleRandomBands.h"
#include "CaWorldInit.h"
#include "LifeRuleRandomizer.h"
#include "LifeRuleTable.h"
#include "neighborhood.h"

#include <chrono>
#include <random>

char LifeSimulation::nextState(int x, int y) const
{
    const Neighborhood n = world.getNeighborhood(x, y, toroidalWorld);
    const uint32_t encoded = packNeighborhood(n, rules->cellBase());
    return rules->apply(encoded);
}

LifeSimulation::LifeSimulation(int width, int height, std::shared_ptr<IRuleSet> rulesIn, IWorldHistory* historyIn)
    : world{width, height, 0}
    , next{width, height, 0}
    , rules{std::move(rulesIn)}
    , history{historyIn}
{
    if (!rules) {
        rules = std::make_shared<ConwayRuleSet>();
    }
}

uint64_t LifeSimulation::ephemeralSeed()
{
    std::random_device rd;
    return (static_cast<uint64_t>(rd()) << 32) ^ static_cast<uint64_t>(rd());
}

void LifeSimulation::resizeGrid(int widthIn, int heightIn)
{
    assert(widthIn % 2 == 1);
    assert(heightIn % 2 == 1);
    world.resize(widthIn, heightIn, 0);
    next.resize(widthIn, heightIn, 0);
}

void LifeSimulation::applyWorldInit(const CaWorldInit& init)
{
    ::applyWorldInit(world, init);
}

void LifeSimulation::step()
{
    if (history) {
        std::vector<char> snap;
        captureCells(snap);
        history->pushSnapshot(snap, width(), height());
    }

    const int w = width();
    const int h = height();
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            next.set(x, y, nextState(x, y));
        }
    }
    world = next;
}

void LifeSimulation::randomizeWorld()
{
    const uint64_t seed = ephemeralSeed();
    const CaWorldInit init = makeDefaultRandomRect(width(), height(), seed);
    applyWorldInit(init);
}

void LifeSimulation::randomizeRules()
{
    randomizeRulesForBand(10, true);
}

void LifeSimulation::randomizeRulesForBand(int band, bool symmetric)
{
    std::random_device rd;
    std::mt19937 rng((static_cast<uint64_t>(rd()) << 32) ^ static_cast<uint64_t>(rd()));
    const int pct = samplePctForBand(band, rng);
    setRuleSet(makeRandomLifeRule(pct, symmetric, rng));
}

void LifeSimulation::fillColors(mssm::Color* pixels, int pixelCount) const
{
    const int w = width();
    const int h = height();
    if (pixelCount < w * h) {
        return;
    }

    const mssm::Color alive{180, 255, 180};
    const mssm::Color dead{20, 40, 20};

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            pixels[y * w + x] = world.get(x, y) ? alive : dead;
        }
    }
}

void LifeSimulation::captureCells(std::vector<char>& out) const
{
    out = world.cells();
}

void LifeSimulation::restoreCells(const std::vector<char>& cells)
{
    if (static_cast<int>(cells.size()) == world.width() * world.height()) {
        world.cells() = cells;
    }
}
