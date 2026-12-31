#ifndef I_RULE_SET_H
#define I_RULE_SET_H

#include <cstdint>
#include <vector>

class IRuleSet
{
public:
    virtual ~IRuleSet() = default;

    virtual int cellBase() const = 0;
    virtual char apply(uint32_t encodedNeighbors) const = 0;
    virtual const std::vector<char>& ruleTable() const = 0;
};

#endif // I_RULE_SET_H
