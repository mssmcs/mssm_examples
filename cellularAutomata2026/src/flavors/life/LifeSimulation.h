#ifndef LIFE_SIMULATION_H
#define LIFE_SIMULATION_H

#include "Grid.h"
#include "IAutomatonSimulation.h"
#include "IWorldHistory.h"
#include "IRuleSet.h"

#include <memory>
#include <random>
#include <vector>

struct CaWorldInit;

class LifeSimulation : public IAutomatonSimulation
{
    Grid<char> world;
    Grid<char> next;
    std::shared_ptr<IRuleSet> rules;
    IWorldHistory* history{nullptr};
    bool toroidalWorld{true};

    char nextState(int x, int y) const;
    static uint64_t ephemeralSeed();

public:
    LifeSimulation(int width, int height, std::shared_ptr<IRuleSet> rulesIn, IWorldHistory* historyIn = nullptr);

    SimulationFlavor flavorId() const override { return SimulationFlavor::Life3; }
    const char* displayName() const override { return "Life 3x3"; }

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

    void fillColors(mssm::Color* pixels, int pixelCount) const override;
    void captureCells(std::vector<char>& out) const override;
    void restoreCells(const std::vector<char>& cells) override;

    void setRuleSet(std::shared_ptr<IRuleSet> rulesIn) { rules = std::move(rulesIn); }
    IRuleSet* ruleSet() const { return rules.get(); }

    const Grid<char>& grid() const { return world; }
};

#endif // LIFE_SIMULATION_H
