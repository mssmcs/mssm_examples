#ifndef BLOCK44_SIMULATION_H
#define BLOCK44_SIMULATION_H

#include "Grid.h"
#include "IAutomatonSimulation.h"

#include <cstdint>
#include <vector>

struct CaWorldInit;

uint32_t rot4x4CW(uint32_t x);

class Block44Simulation : public IAutomatonSimulation
{
    Grid<char> world;
    Grid<char> next;
    std::vector<uint32_t> rule;
    std::vector<int> symmetryMap;
    std::vector<int> rMap;
    std::vector<int> orbitSize;
    std::vector<uint32_t> symRule;
    bool toroidalWorld{true};

    void buildSymmetryMap();
    uint32_t applyRule(uint32_t n) const;
    static uint64_t ephemeralSeed();

public:
    explicit Block44Simulation(int width, int height);

    static int expectedSymRuleSize();
    void captureSymRule(std::vector<uint32_t>& out) const { out = symRule; }
    bool applySymRule(const std::vector<uint32_t>& symRuleIn);

    SimulationFlavor flavorId() const override { return SimulationFlavor::Block44; }
    const char* displayName() const override { return "Block 4x4"; }

    int width() const override { return world.width(); }
    int height() const override { return world.height(); }

    char get(int x, int y) const override { return world.get(x, y); }
    void set(int x, int y, char value) override { world.set(x, y, value); }

    bool isToroidal() const override { return toroidalWorld; }
    void setToroidal(bool toroidal) override { toroidalWorld = toroidal; }
    void resizeGrid(int widthIn, int heightIn) override;

    void step() override;
    void randomizeWorld() override;
    void applyWorldInit(const CaWorldInit& init) override;
    void randomizeRules() override;
    void randomizeRulesForBand(int band, bool symmetric) override;
    bool supportsRuleRandomize() const override { return true; }

    void randomizeRulesWithPct(int pct);

    void fillColors(mssm::Color* pixels, int pixelCount) const override;
    void captureCells(std::vector<char>& out) const override;
    void restoreCells(const std::vector<char>& cells) override;

    const Grid<char>& grid() const { return world; }
};

#endif // BLOCK44_SIMULATION_H
