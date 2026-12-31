#ifndef CONWAY_RULE_SET_H
#define CONWAY_RULE_SET_H

#include "IRuleSet.h"

#include <vector>

class ConwayRuleSet : public IRuleSet
{
    std::vector<char> table;

public:
    ConwayRuleSet();

    int cellBase() const override { return 2; }
    char apply(uint32_t encodedNeighbors) const override;
    const std::vector<char>& ruleTable() const override { return table; }
};

#endif // CONWAY_RULE_SET_H
