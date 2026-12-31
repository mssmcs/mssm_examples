#include "Block44Simulation.h"
#include "CaRuleRandomBands.h"
#include "CaSimulationController.h"
#include "LifeRuleRandomizer.h"
#include "LifeRuleTable.h"
#include "LifeSimulation.h"

#include <gtest/gtest.h>
#include <random>
#include <vector>

namespace {

int symRulePopcount(const std::vector<uint32_t>& symRule)
{
    int total = 0;
    for (uint32_t v : symRule) {
        for (int bit = 0; bit < 4; ++bit) {
            if ((v >> bit) & 1u) {
                ++total;
            }
        }
    }
    return total;
}

} // namespace

TEST(CaRuleRandomBands, BandFromDigitKey)
{
    EXPECT_EQ(bandFromDigitKey('0'), 0);
    EXPECT_EQ(bandFromDigitKey('9'), 9);
    EXPECT_EQ(bandFromDigitKey(')'), 0);
    EXPECT_EQ(bandFromDigitKey('('), 9);
    EXPECT_EQ(bandFromDigitKey('-'), 10);
    EXPECT_EQ(bandFromDigitKey('_'), 10);
    EXPECT_EQ(bandFromDigitKey('A'), -1);
}

TEST(CaRuleRandomBands, SamplePctRanges)
{
    std::mt19937 rng(12345);

    for (int trial = 0; trial < 200; ++trial) {
        const int pct0 = samplePctForBand(0, rng);
        EXPECT_GE(pct0, 1);
        EXPECT_LE(pct0, 9);

        const int pct3 = samplePctForBand(3, rng);
        EXPECT_GE(pct3, 30);
        EXPECT_LE(pct3, 39);

        const int pctWild = samplePctForBand(10, rng);
        EXPECT_GE(pctWild, 1);
        EXPECT_LE(pctWild, 100);
    }
}

TEST(LifeRuleRandomizer, Produces512ByteRules)
{
    std::mt19937 rng(99);
    const auto rules = makeRandomLifeRule(25, true, rng);
    ASSERT_NE(rules, nullptr);
    EXPECT_EQ(rules->ruleTable().size(), 512u);
    EXPECT_EQ(rules->ruleTable()[0], 0);
}

TEST(LifeRuleRandomizer, SymmetricRulesRespectD4Groups)
{
    std::mt19937 rng(7);
    const auto rules = makeRandomLifeRule(50, true, rng);
    const std::vector<int>& ruleMap = lifeD4RuleMap();
    const std::vector<char>& table = rules->ruleTable();

    for (int i = 1; i < 512; ++i) {
        for (int j = i + 1; j < 512; ++j) {
            if (ruleMap[static_cast<size_t>(i)] == ruleMap[static_cast<size_t>(j)]) {
                EXPECT_EQ(table[static_cast<size_t>(i)], table[static_cast<size_t>(j)]);
            }
        }
    }
}

TEST(LifeSimulation, RandomizeRulesForBandChangesRule)
{
    LifeSimulation sim(15, 15, std::make_shared<ConwayRuleSet>());
    const std::vector<char> before = sim.ruleSet()->ruleTable();

    sim.randomizeRulesForBand(3, true);

    EXPECT_NE(sim.ruleSet()->ruleTable(), before);
    EXPECT_EQ(sim.ruleSet()->ruleTable().size(), 512u);
}

TEST(Block44Simulation, HigherPctProducesDenserRules)
{
    Block44Simulation sparse(32, 32);
    Block44Simulation dense(32, 32);

    int sparseTotal = 0;
    int denseTotal = 0;

    for (int i = 0; i < 40; ++i) {
        sparse.randomizeRulesWithPct(5);
        dense.randomizeRulesWithPct(90);

        std::vector<uint32_t> symSparse;
        std::vector<uint32_t> symDense;
        sparse.captureSymRule(symSparse);
        dense.captureSymRule(symDense);

        sparseTotal += symRulePopcount(symSparse);
        denseTotal += symRulePopcount(symDense);
    }

    EXPECT_GT(denseTotal, sparseTotal);
}

TEST(CaSimulationController, StartRandomCandidateSetsInitAndRule)
{
    CaSimulationController controller;
    controller.setFlavor(SimulationFlavor::Life3);

    LifeSimulation* life = dynamic_cast<LifeSimulation*>(controller.sim());
    ASSERT_NE(life, nullptr);
    const std::vector<char> before = life->ruleSet()->ruleTable();
    ASSERT_FALSE(controller.lastAppliedInit().has_value());

    controller.startRandomCandidate(2, true, false);

    EXPECT_TRUE(controller.lastAppliedInit().has_value());
    EXPECT_NE(life->ruleSet()->ruleTable(), before);
}
