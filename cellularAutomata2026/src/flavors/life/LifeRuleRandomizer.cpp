#include "LifeRuleRandomizer.h"

#include "LifeRuleLibrary.h"
#include "neighborhood.h"

#include <vector>

namespace {

constexpr int kLifeBase = 2;
constexpr int kNumPatterns = 512;

void rotate90(const Neighborhood& src, Neighborhood& dst)
{
    dst[0] = src[2];
    dst[1] = src[5];
    dst[2] = src[8];
    dst[3] = src[1];
    dst[4] = src[4];
    dst[5] = src[7];
    dst[6] = src[0];
    dst[7] = src[3];
    dst[8] = src[6];
}

void rotate180(const Neighborhood& src, Neighborhood& dst)
{
    dst[0] = src[8];
    dst[1] = src[7];
    dst[2] = src[6];
    dst[3] = src[5];
    dst[4] = src[4];
    dst[5] = src[3];
    dst[6] = src[2];
    dst[7] = src[1];
    dst[8] = src[0];
}

void rotate270(const Neighborhood& src, Neighborhood& dst)
{
    dst[0] = src[6];
    dst[1] = src[3];
    dst[2] = src[0];
    dst[3] = src[7];
    dst[4] = src[4];
    dst[5] = src[1];
    dst[6] = src[8];
    dst[7] = src[5];
    dst[8] = src[2];
}

void hflip(const Neighborhood& src, Neighborhood& dst)
{
    dst[0] = src[2];
    dst[1] = src[1];
    dst[2] = src[0];
    dst[3] = src[5];
    dst[4] = src[4];
    dst[5] = src[3];
    dst[6] = src[8];
    dst[7] = src[7];
    dst[8] = src[6];
}

void vflip(const Neighborhood& src, Neighborhood& dst)
{
    dst[0] = src[6];
    dst[1] = src[7];
    dst[2] = src[8];
    dst[3] = src[3];
    dst[4] = src[4];
    dst[5] = src[5];
    dst[6] = src[0];
    dst[7] = src[1];
    dst[8] = src[2];
}

void transpose1(const Neighborhood& src, Neighborhood& dst)
{
    dst[0] = src[0];
    dst[1] = src[3];
    dst[2] = src[6];
    dst[3] = src[1];
    dst[4] = src[4];
    dst[5] = src[7];
    dst[6] = src[2];
    dst[7] = src[5];
    dst[8] = src[8];
}

void transpose2(const Neighborhood& src, Neighborhood& dst)
{
    dst[0] = src[8];
    dst[1] = src[5];
    dst[2] = src[2];
    dst[3] = src[7];
    dst[4] = src[4];
    dst[5] = src[1];
    dst[6] = src[6];
    dst[7] = src[3];
    dst[8] = src[0];
}

std::vector<int> allSymmetry2(int packed, int base)
{
    Neighborhood orig{};
    unpackNeighborhood(static_cast<uint32_t>(packed), base, orig);
    Neighborhood sym{};

    std::vector<int> result(8);
    result[0] = packed;

    rotate270(orig, sym);
    result[1] = static_cast<int>(packNeighborhood(sym, base));

    rotate180(orig, sym);
    result[2] = static_cast<int>(packNeighborhood(sym, base));

    rotate90(orig, sym);
    result[3] = static_cast<int>(packNeighborhood(sym, base));

    vflip(orig, sym);
    result[4] = static_cast<int>(packNeighborhood(sym, base));

    transpose1(orig, sym);
    result[5] = static_cast<int>(packNeighborhood(sym, base));

    hflip(orig, sym);
    result[6] = static_cast<int>(packNeighborhood(sym, base));

    transpose2(orig, sym);
    result[7] = static_cast<int>(packNeighborhood(sym, base));

    return result;
}

std::vector<int> buildRuleMap(int& numRulesOut, int base)
{
    std::vector<int> ruleMap(kNumPatterns, -1);
    int ruleNum = 0;

    for (int i = 0; i < kNumPatterns; ++i) {
        bool usedRuleNum = false;
        const auto sym = allSymmetry2(i, base);
        for (int idx : sym) {
            if (ruleMap[idx] == -1) {
                ruleMap[idx] = ruleNum;
                usedRuleNum = true;
            }
        }
        if (usedRuleNum) {
            ++ruleNum;
        }
    }

    numRulesOut = ruleNum;
    return ruleMap;
}

const std::vector<int>& cachedRuleMap()
{
    static int numRules = 0;
    static const std::vector<int> map = buildRuleMap(numRules, kLifeBase);
    return map;
}

int cachedSymmetricGroupCount()
{
    static int numRules = 0;
    static const std::vector<int> map = buildRuleMap(numRules, kLifeBase);
    (void)map;
    return numRules;
}

bool rngPercent(int pct, std::mt19937& rng)
{
    std::uniform_int_distribution<int> d(0, 99);
    return d(rng) < pct;
}

} // namespace

int lifeSymmetricGroupCount()
{
    return cachedSymmetricGroupCount();
}

const std::vector<int>& lifeD4RuleMap()
{
    return cachedRuleMap();
}

std::shared_ptr<IRuleSet> makeRandomLifeRule(int pct, bool symmetric, std::mt19937& rng)
{
    if (symmetric) {
        const int groupCount = cachedSymmetricGroupCount();
        const std::vector<int>& ruleMap = cachedRuleMap();

        std::vector<char> symRule(static_cast<size_t>(groupCount), 0);
        for (int i = 1; i < groupCount; ++i) {
            symRule[static_cast<size_t>(i)] = rngPercent(pct, rng) ? 1 : 0;
        }

        std::vector<char> expanded(kNumPatterns, 0);
        for (int i = 0; i < kNumPatterns; ++i) {
            expanded[static_cast<size_t>(i)] = symRule[static_cast<size_t>(ruleMap[static_cast<size_t>(i)])];
        }

        return std::make_shared<VectorRuleSet>(kLifeBase, std::move(expanded));
    }

    std::vector<char> rule(kNumPatterns, 0);
    for (int i = 1; i < kNumPatterns; ++i) {
        rule[static_cast<size_t>(i)] = rngPercent(pct, rng) ? 1 : 0;
    }

    return std::make_shared<VectorRuleSet>(kLifeBase, std::move(rule));
}
