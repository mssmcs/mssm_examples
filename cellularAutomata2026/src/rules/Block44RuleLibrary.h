#ifndef BLOCK44_RULE_LIBRARY_H

#define BLOCK44_RULE_LIBRARY_H



#include "CaWorldInit.h"



#include <cstdint>

#include <string>

#include <vector>



class Block44Simulation;



struct Block44RuleEntry

{

    std::string note;

    int rating{0};

    std::vector<uint32_t> symRule;

    CaWorldEnvelope world;

    std::vector<CaWorldInit> inits;

};



class Block44RuleLibrary

{

    std::vector<Block44RuleEntry> entries;

    int currentIndex{-1};

    int currentInitIndex{0};



public:

    static constexpr int kFormatVersion = 2;



    int entryCount() const { return static_cast<int>(entries.size()); }

    int currentRuleIndex() const { return currentIndex; }

    int initIndex() const { return currentInitIndex; }

    int initCountForCurrentEntry() const;



    const Block44RuleEntry& entryAt(int index) const;

    Block44RuleEntry& entryAt(int index);



    bool loadFromFile(const std::string& path);

    bool saveToFile(const std::string& path) const;



    bool selectIndex(int index);

    bool nextIndex();

    bool prevIndex();



    bool saveCurrentFromSimulation(Block44Simulation& sim,

                                   const CaWorldInit& initRecipe,

                                   bool initFromProvenance);



    bool applyCurrentToSimulation(Block44Simulation& sim) const;

    bool applyIndexToSimulation(int index, Block44Simulation& sim);

    bool applyInitToSimulation(Block44Simulation& sim, int initIndex) const;

    bool nextInit(Block44Simulation& sim);

    bool prevInit(Block44Simulation& sim);

    const CaWorldInit* currentInitRecipe() const;

};



#endif // BLOCK44_RULE_LIBRARY_H

