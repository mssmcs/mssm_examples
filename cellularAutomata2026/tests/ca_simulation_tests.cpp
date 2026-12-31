#include "Block44Simulation.h"
#include "Grid.h"
#include "LifeRuleTable.h"
#include "LifeSimulation.h"

#include <gtest/gtest.h>
#include <vector>

TEST(LifeSimulation, StillLifeBlockDoesNotChange)
{
    LifeSimulation sim(16, 16, std::make_shared<ConwayRuleSet>());
    sim.set(5, 5, 1);
    sim.set(6, 5, 1);
    sim.set(5, 6, 1);
    sim.set(6, 6, 1);

    sim.step();

    EXPECT_EQ(sim.get(5, 5), 1);
    EXPECT_EQ(sim.get(6, 5), 1);
    EXPECT_EQ(sim.get(5, 6), 1);
    EXPECT_EQ(sim.get(6, 6), 1);
}

TEST(LifeSimulation, GliderStepChangesPattern)
{
    LifeSimulation sim(16, 16, std::make_shared<ConwayRuleSet>());
    sim.set(1, 0, 1);
    sim.set(2, 1, 1);
    sim.set(0, 2, 1);
    sim.set(1, 2, 1);
    sim.set(2, 2, 1);

    sim.step();

    EXPECT_EQ(sim.get(2, 1), 1);
    EXPECT_EQ(sim.get(1, 2), 1);
    EXPECT_EQ(sim.get(2, 2), 1);
    EXPECT_EQ(sim.get(1, 0), 0);
    EXPECT_EQ(sim.get(0, 2), 0);
}

TEST(LifeSimulation, DimensionsAreOdd)
{
    LifeSimulation sim(31, 31, std::make_shared<ConwayRuleSet>());
    EXPECT_EQ(sim.width(), 31);
    EXPECT_EQ(sim.height(), 31);
    sim.step();
    SUCCEED();
}

TEST(Block44Simulation, DimensionsAreEven)
{
    Block44Simulation sim(32, 32);
    EXPECT_EQ(sim.width(), 32);
    EXPECT_EQ(sim.height(), 32);
    sim.step();
    SUCCEED();
}

TEST(Grid, Get4x4AsBitsRespectsToroidalFlag)
{
    Grid<char> grid(4, 4, 0);
    grid.set(0, 0, 1);

    const uint32_t wrapped = grid.get4x4AsBits(3, 3, true);
    const uint32_t bounded = grid.get4x4AsBits(3, 3, false);

    EXPECT_NE(wrapped, bounded);
    EXPECT_NE(wrapped, 0u);
    EXPECT_EQ(bounded, 0u);
}

TEST(Block44Simulation, NonToroidalTopLeftBlockSeesDeadOutside)
{
    Block44Simulation sim(6, 6);
    sim.setToroidal(false);
    sim.set(0, 0, 1);

    std::vector<uint32_t> symRule;
    sim.captureSymRule(symRule);
    for (uint32_t& orbit : symRule) {
        orbit = 0xFu;
    }
    sim.applySymRule(symRule);

    sim.step();

    EXPECT_EQ(sim.get(0, 0), 1);
    EXPECT_EQ(sim.get(1, 0), 1);
    EXPECT_EQ(sim.get(0, 1), 1);
    EXPECT_EQ(sim.get(1, 1), 1);
}

TEST(ConwayRuleSet, TableSizeIs512)
{
    ConwayRuleSet rules;
    EXPECT_EQ(rules.cellBase(), 2);
    EXPECT_EQ(rules.ruleTable().size(), 512u);
}
