#ifndef LIFE_RULE_RANDOMIZER_H
#define LIFE_RULE_RANDOMIZER_H

#include "IRuleSet.h"

#include <memory>
#include <random>

std::shared_ptr<IRuleSet> makeRandomLifeRule(int pct, bool symmetric, std::mt19937& rng);

int lifeSymmetricGroupCount();

const std::vector<int>& lifeD4RuleMap();

#endif // LIFE_RULE_RANDOMIZER_H
