#ifndef CA_RULE_LIBRARY_H

#define CA_RULE_LIBRARY_H



#include "Block44RuleLibrary.h"

#include "CaSavePaths.h"

#include "CaWorldInit.h"

#include "IAutomatonSimulation.h"

#include "LifeRuleLibrary.h"



class CaRuleLibrary

{

    LifeRuleLibrary lifeLibrary;

    Block44RuleLibrary block44Library;



public:

    bool loadForFlavor(SimulationFlavor flavor);

    bool saveForFlavor(SimulationFlavor flavor) const;



    int entryCount(SimulationFlavor flavor) const;

    int currentRuleIndex(SimulationFlavor flavor) const;



    bool nextRule(SimulationFlavor flavor);

    bool prevRule(SimulationFlavor flavor);

    bool nextInit(IAutomatonSimulation& sim, SimulationFlavor flavor);

    bool prevInit(IAutomatonSimulation& sim, SimulationFlavor flavor);

    int initIndex(SimulationFlavor flavor) const;

    int initCount(SimulationFlavor flavor) const;

    const CaWorldInit* currentInit(SimulationFlavor flavor) const;



    bool saveCurrentRule(IAutomatonSimulation& sim,

                         SimulationFlavor flavor,

                         const CaWorldInit& initRecipe,

                         bool initFromProvenance);



    bool applyCurrentRule(IAutomatonSimulation& sim, SimulationFlavor flavor);

    bool applyRuleIndex(IAutomatonSimulation& sim, SimulationFlavor flavor, int index);

    bool applyInitIndex(IAutomatonSimulation& sim, SimulationFlavor flavor, int initIndex);

    std::string entryNote(SimulationFlavor flavor, int index) const;

    int initCountForEntry(SimulationFlavor flavor, int ruleIndex) const;

    std::string initLabel(SimulationFlavor flavor, int ruleIndex, int initIndex) const;



    LifeRuleLibrary& life() { return lifeLibrary; }

    const LifeRuleLibrary& life() const { return lifeLibrary; }



    Block44RuleLibrary& block44() { return block44Library; }

    const Block44RuleLibrary& block44() const { return block44Library; }

};



#endif // CA_RULE_LIBRARY_H

