#ifndef LIFE_RULE_LIBRARY_H

#define LIFE_RULE_LIBRARY_H



#include "CaWorldInit.h"

#include "IRuleSet.h"



#include <memory>

#include <string>

#include <vector>



class LifeSimulation;



class VectorRuleSet : public IRuleSet

{

    std::vector<char> table;

    int base{2};



public:

    VectorRuleSet(int cellBase, std::vector<char> rule);



    int cellBase() const override { return base; }

    char apply(uint32_t encodedNeighbors) const override;

    const std::vector<char>& ruleTable() const override { return table; }

};



struct LifeRuleEntry

{

    std::string note;

    int rating{0};

    std::vector<char> rule;

    CaWorldEnvelope world;

    std::vector<CaWorldInit> inits;

};



class LifeRuleLibrary

{

    std::vector<LifeRuleEntry> entries;

    int currentIndex{-1};

    int currentInitIndex{0};



public:

    static constexpr int kFormatVersion = 2;

    static constexpr int kBinaryRuleSize = 512;



    int entryCount() const { return static_cast<int>(entries.size()); }

    int currentRuleIndex() const { return currentIndex; }

    int initIndex() const { return currentInitIndex; }

    int initCountForCurrentEntry() const;

    const LifeRuleEntry& entryAt(int index) const;

    LifeRuleEntry& entryAt(int index);



    bool loadFromFile(const std::string& path);

    bool saveToFile(const std::string& path) const;



    bool selectIndex(int index);

    bool nextIndex();

    bool prevIndex();



    bool saveCurrentFromSimulation(LifeSimulation& sim,

                                   const CaWorldInit& initRecipe,

                                   bool initFromProvenance);



    bool applyCurrentToSimulation(LifeSimulation& sim) const;

    bool applyIndexToSimulation(int index, LifeSimulation& sim);

    bool applyInitToSimulation(LifeSimulation& sim, int initIndex) const;

    bool nextInit(LifeSimulation& sim);

    bool prevInit(LifeSimulation& sim);

    const CaWorldInit* currentInitRecipe() const;

};



#endif // LIFE_RULE_LIBRARY_H

