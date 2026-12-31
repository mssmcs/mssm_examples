#include "CaRuleLibrary.h"



#include "Block44Simulation.h"

#include "LifeSimulation.h"

#include <string>



bool CaRuleLibrary::loadForFlavor(SimulationFlavor flavor)

{

    const std::string path = CaSavePaths::engineLibraryPath(flavor);

    switch (flavor) {

    case SimulationFlavor::Life3:

        return lifeLibrary.loadFromFile(path);

    case SimulationFlavor::Block44:

        return block44Library.loadFromFile(path);

    }

    return false;

}



bool CaRuleLibrary::saveForFlavor(SimulationFlavor flavor) const

{

    if (!CaSavePaths::ensureEngineFolder(flavor)) {

        return false;

    }



    const std::string path = CaSavePaths::engineLibraryPath(flavor);

    switch (flavor) {

    case SimulationFlavor::Life3:

        return lifeLibrary.saveToFile(path);

    case SimulationFlavor::Block44:

        return block44Library.saveToFile(path);

    }

    return false;

}



int CaRuleLibrary::entryCount(SimulationFlavor flavor) const

{

    switch (flavor) {

    case SimulationFlavor::Life3:

        return lifeLibrary.entryCount();

    case SimulationFlavor::Block44:

        return block44Library.entryCount();

    }

    return 0;

}



int CaRuleLibrary::currentRuleIndex(SimulationFlavor flavor) const

{

    switch (flavor) {

    case SimulationFlavor::Life3:

        return lifeLibrary.currentRuleIndex();

    case SimulationFlavor::Block44:

        return block44Library.currentRuleIndex();

    }

    return -1;

}



bool CaRuleLibrary::nextRule(SimulationFlavor flavor)

{

    switch (flavor) {

    case SimulationFlavor::Life3:

        return lifeLibrary.nextIndex();

    case SimulationFlavor::Block44:

        return block44Library.nextIndex();

    }

    return false;

}



bool CaRuleLibrary::prevRule(SimulationFlavor flavor)

{

    switch (flavor) {

    case SimulationFlavor::Life3:

        return lifeLibrary.prevIndex();

    case SimulationFlavor::Block44:

        return block44Library.prevIndex();

    }

    return false;

}



bool CaRuleLibrary::nextInit(IAutomatonSimulation& sim, SimulationFlavor flavor)

{

    switch (flavor) {

    case SimulationFlavor::Life3:

        return lifeLibrary.nextInit(static_cast<LifeSimulation&>(sim));

    case SimulationFlavor::Block44:

        return block44Library.nextInit(static_cast<Block44Simulation&>(sim));

    }

    return false;

}



bool CaRuleLibrary::prevInit(IAutomatonSimulation& sim, SimulationFlavor flavor)

{

    switch (flavor) {

    case SimulationFlavor::Life3:

        return lifeLibrary.prevInit(static_cast<LifeSimulation&>(sim));

    case SimulationFlavor::Block44:

        return block44Library.prevInit(static_cast<Block44Simulation&>(sim));

    }

    return false;

}



int CaRuleLibrary::initIndex(SimulationFlavor flavor) const

{

    switch (flavor) {

    case SimulationFlavor::Life3:

        return lifeLibrary.initIndex();

    case SimulationFlavor::Block44:

        return block44Library.initIndex();

    }

    return 0;

}



int CaRuleLibrary::initCount(SimulationFlavor flavor) const

{

    switch (flavor) {

    case SimulationFlavor::Life3:

        return lifeLibrary.initCountForCurrentEntry();

    case SimulationFlavor::Block44:

        return block44Library.initCountForCurrentEntry();

    }

    return 0;

}



const CaWorldInit* CaRuleLibrary::currentInit(SimulationFlavor flavor) const

{

    switch (flavor) {

    case SimulationFlavor::Life3:

        return lifeLibrary.currentInitRecipe();

    case SimulationFlavor::Block44:

        return block44Library.currentInitRecipe();

    }

    return nullptr;

}



bool CaRuleLibrary::saveCurrentRule(IAutomatonSimulation& sim,

                                    SimulationFlavor flavor,

                                    const CaWorldInit& initRecipe,

                                    bool initFromProvenance)

{

    if (!CaSavePaths::ensureEngineFolder(flavor)) {

        return false;

    }



    bool saved = false;

    switch (flavor) {

    case SimulationFlavor::Life3:

        saved = lifeLibrary.saveCurrentFromSimulation(static_cast<LifeSimulation&>(sim),

                                                      initRecipe,

                                                      initFromProvenance);

        break;

    case SimulationFlavor::Block44:

        saved = block44Library.saveCurrentFromSimulation(static_cast<Block44Simulation&>(sim),

                                                         initRecipe,

                                                         initFromProvenance);

        break;

    default:

        return false;

    }



    if (!saved) {

        return false;

    }



    return saveForFlavor(flavor);

}



bool CaRuleLibrary::applyRuleIndex(IAutomatonSimulation& sim, SimulationFlavor flavor, int index)

{

    switch (flavor) {

    case SimulationFlavor::Life3:

        return lifeLibrary.applyIndexToSimulation(index, static_cast<LifeSimulation&>(sim));

    case SimulationFlavor::Block44:

        return block44Library.applyIndexToSimulation(index, static_cast<Block44Simulation&>(sim));

    }

    return false;

}



bool CaRuleLibrary::applyInitIndex(IAutomatonSimulation& sim, SimulationFlavor flavor, int initIndex)

{

    switch (flavor) {

    case SimulationFlavor::Life3:

        return lifeLibrary.applyInitToSimulation(static_cast<LifeSimulation&>(sim), initIndex);

    case SimulationFlavor::Block44:

        return block44Library.applyInitToSimulation(static_cast<Block44Simulation&>(sim), initIndex);

    }

    return false;

}



std::string CaRuleLibrary::entryNote(SimulationFlavor flavor, int index) const

{

    switch (flavor) {

    case SimulationFlavor::Life3:

        if (index >= 0 && index < lifeLibrary.entryCount()) {

            const std::string& note = lifeLibrary.entryAt(index).note;

            return note.empty() ? ("rule " + std::to_string(index + 1)) : note;

        }

        break;

    case SimulationFlavor::Block44:

        if (index >= 0 && index < block44Library.entryCount()) {

            const std::string& note = block44Library.entryAt(index).note;

            return note.empty() ? ("rule " + std::to_string(index + 1)) : note;

        }

        break;

    default:

        break;

    }

    return {};

}



int CaRuleLibrary::initCountForEntry(SimulationFlavor flavor, int ruleIndex) const

{

    switch (flavor) {

    case SimulationFlavor::Life3:

        if (ruleIndex >= 0 && ruleIndex < lifeLibrary.entryCount()) {

            return static_cast<int>(lifeLibrary.entryAt(ruleIndex).inits.size());

        }

        break;

    case SimulationFlavor::Block44:

        if (ruleIndex >= 0 && ruleIndex < block44Library.entryCount()) {

            return static_cast<int>(block44Library.entryAt(ruleIndex).inits.size());

        }

        break;

    default:

        break;

    }

    return 0;

}



std::string CaRuleLibrary::initLabel(SimulationFlavor flavor, int ruleIndex, int initIndex) const

{

    const CaWorldInit* init = nullptr;

    switch (flavor) {

    case SimulationFlavor::Life3:

        if (ruleIndex >= 0 && ruleIndex < lifeLibrary.entryCount()) {

            const auto& inits = lifeLibrary.entryAt(ruleIndex).inits;

            if (initIndex >= 0 && initIndex < static_cast<int>(inits.size())) {

                init = &inits[static_cast<size_t>(initIndex)];

            }

        }

        break;

    case SimulationFlavor::Block44:

        if (ruleIndex >= 0 && ruleIndex < block44Library.entryCount()) {

            const auto& inits = block44Library.entryAt(ruleIndex).inits;

            if (initIndex >= 0 && initIndex < static_cast<int>(inits.size())) {

                init = &inits[static_cast<size_t>(initIndex)];

            }

        }

        break;

    default:

        break;

    }

    if (!init) {

        return {};

    }

    if (!init->name.empty()) {

        return init->name + " (" + init->kind + ")";

    }

    return init->kind;

}



bool CaRuleLibrary::applyCurrentRule(IAutomatonSimulation& sim, SimulationFlavor flavor)

{

    const int index = currentRuleIndex(flavor);

    if (index < 0) {

        return false;

    }

    return applyRuleIndex(sim, flavor, index);

}

