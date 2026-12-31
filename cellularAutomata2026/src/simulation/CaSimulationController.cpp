#include "CaSimulationController.h"



#include "Block44Simulation.h"
#include "CaGridDefaults.h"
#include "LifeRuleTable.h"

#include "LifeSimulation.h"



#include <algorithm>

#include <memory>



namespace {



int defaultGridSizeForFlavor(SimulationFlavor flavor)

{

    return flavor == SimulationFlavor::Life3 ? kDefaultLifeGridSize : kDefaultBlock44GridSize;

}



std::unique_ptr<IAutomatonSimulation> createSimulation(SimulationFlavor flavor,

                                                         int gridWidth,

                                                         int gridHeight,

                                                         IWorldHistory* history)

{

    switch (flavor) {

    case SimulationFlavor::Life3:

        return std::make_unique<LifeSimulation>(

            gridWidth,

            gridHeight,

            std::make_shared<ConwayRuleSet>(),

            history);

    case SimulationFlavor::Block44:

        return std::make_unique<Block44Simulation>(gridWidth, gridHeight);

    default:

        return std::make_unique<Block44Simulation>(gridWidth, gridHeight);

    }

}



} // namespace



CaSimulationController::CaSimulationController()

{

    gridWidth = kDefaultBlock44GridSize;

    gridHeight = kDefaultBlock44GridSize;

    lastTick = std::chrono::steady_clock::now();

    simulation = createSimulation(activeFlavor, gridWidth, gridHeight, &history);

    applyStartupState(activeFlavor);

}



uint64_t CaSimulationController::ephemeralSeed()

{

    std::random_device rd;

    return (static_cast<uint64_t>(rd()) << 32) ^ static_cast<uint64_t>(rd());

}



void CaSimulationController::recreateSimulation(SimulationFlavor flavor, int width, int height)

{

    gridWidth = width;

    gridHeight = height;

    simulation = createSimulation(flavor, gridWidth, gridHeight, &history);

}



void CaSimulationController::applyStartupState(SimulationFlavor flavor)

{

    ruleLibrary.loadForFlavor(flavor);



    if (simulation && ruleLibrary.entryCount(flavor) > 0) {

        if (ruleLibrary.applyCurrentRule(*simulation, flavor)) {

            gridWidth = simulation->width();

            gridHeight = simulation->height();

            lastWorldInit.reset();

            worldInitDirty = false;

            return;

        }

    }



    if (simulation) {

        simulation->randomizeWorld();

        if (simulation->supportsRuleRandomize()) {

            simulation->randomizeRules();

        }

        lastWorldInit.reset();

        worldInitDirty = false;

    }

}



void CaSimulationController::setFlavor(SimulationFlavor flavor)

{

    if (flavor == activeFlavor && simulation) {

        return;

    }



    activeFlavor = flavor;

    history.clear();

    lastWorldInit.reset();

    worldInitDirty = false;

    const int size = defaultGridSizeForFlavor(flavor);

    gridWidth = size;

    gridHeight = size;

    simulation = createSimulation(flavor, gridWidth, gridHeight, &history);

    applyStartupState(flavor);

}



void CaSimulationController::stepOnce()

{

    if (simulation) {

        simulation->step();

    }

}



void CaSimulationController::tick(std::chrono::steady_clock::time_point now)

{

    if (!running || !simulation) {

        lastTick = now;

        return;

    }



    const double dt = std::chrono::duration<double>(now - lastTick).count();

    lastTick = now;

    stepAccumulator += dt * stepsPerSecond;



    while (stepAccumulator >= 1.0) {

        simulation->step();

        stepAccumulator -= 1.0;

    }

}



void CaSimulationController::randomizeWorld()

{

    if (!simulation) {

        return;

    }



    const uint64_t seed = ephemeralSeed();

    CaWorldInit init = makeDefaultRandomRect(simulation->width(), simulation->height(), seed);

    if (activeFlavor == SimulationFlavor::Block44) {

        init.rectWidth = 20;

        init.rectHeight = 20;

        init.pctLive = 0.20;

    }

    simulation->applyWorldInit(init);

    lastWorldInit = init;

    worldInitDirty = false;

}



void CaSimulationController::applySmallRandomWorld()

{

    if (!simulation) {

        return;

    }



    const uint64_t seed = ephemeralSeed();

    CaWorldInit init = makeSmallRandomRect(simulation->width(), simulation->height(), seed);

    simulation->applyWorldInit(init);

    lastWorldInit = init;

    worldInitDirty = false;

}



void CaSimulationController::applySymmetricWorldD4()

{

    if (!simulation) {

        return;

    }



    const uint64_t seed = ephemeralSeed();

    const double pctLive = 0.01 * static_cast<double>((seed % 41) + 10);

    const int stampSize = defaultSymmetricStampSize(activeFlavor == SimulationFlavor::Block44);

    CaWorldInit init = makeSymmetricRandomInit("d4", pctLive, seed, stampSize);

    simulation->applyWorldInit(init);

    lastWorldInit = init;

    worldInitDirty = false;

}



void CaSimulationController::applySymmetricWorldC4()

{

    if (!simulation) {

        return;

    }



    const uint64_t seed = ephemeralSeed();

    const double pctLive = 0.01 * static_cast<double>((seed % 41) + 10);

    const int stampSize = defaultSymmetricStampSize(activeFlavor == SimulationFlavor::Block44);

    CaWorldInit init = makeSymmetricRandomInit("c4", pctLive, seed, stampSize);

    simulation->applyWorldInit(init);

    lastWorldInit = init;

    worldInitDirty = false;

}



void CaSimulationController::toggleToroidal()

{

    if (simulation) {

        simulation->setToroidal(!simulation->isToroidal());

    }

}



void CaSimulationController::markWorldEdited()

{

    worldInitDirty = true;

    lastWorldInit.reset();

}



void CaSimulationController::randomizeRules()

{

    startRandomCandidate(10, true, false);

}



void CaSimulationController::startRandomCandidate(int band, bool symmetric, bool ctrlDown)

{

    if (!simulation) {

        return;

    }



    if (ctrlDown) {

        applySymmetricWorldD4();

    }

    else {

        randomizeWorld();

    }



    simulation->randomizeRulesForBand(band, symmetric);

}



bool CaSimulationController::saveCurrentRule()

{

    if (!simulation) {

        return false;

    }



    CaWorldInit recipe;

    const bool fromProvenance = lastWorldInit.has_value() && !worldInitDirty;

    if (fromProvenance) {

        recipe = *lastWorldInit;

    }

    else {

        recipe.name = "saved rule";

    }



    return ruleLibrary.saveCurrentRule(*simulation, activeFlavor, recipe, fromProvenance);

}



bool CaSimulationController::isToroidal() const

{

    return simulation && simulation->isToroidal();

}



bool CaSimulationController::selectSavedRuleAt(int index)

{

    if (!simulation || index < 0 || index >= savedRuleCount()) {

        return false;

    }



    const bool applied = ruleLibrary.applyRuleIndex(*simulation, activeFlavor, index);

    if (applied) {

        gridWidth = simulation->width();

        gridHeight = simulation->height();

        if (const CaWorldInit* init = ruleLibrary.currentInit(activeFlavor)) {

            lastWorldInit = *init;

            worldInitDirty = false;

        }

        else {

            lastWorldInit.reset();

            worldInitDirty = false;

        }

    }

    return applied;

}



bool CaSimulationController::selectSavedInitAt(int initIndex)

{

    if (!simulation || initIndex < 0 || initIndex >= savedInitCount()) {

        return false;

    }



    if (!ruleLibrary.applyInitIndex(*simulation, activeFlavor, initIndex)) {

        return false;

    }



    if (const CaWorldInit* init = ruleLibrary.currentInit(activeFlavor)) {

        lastWorldInit = *init;

        worldInitDirty = false;

    }

    else {

        lastWorldInit.reset();

        worldInitDirty = true;

    }

    return true;

}



bool CaSimulationController::nextSavedRule()

{

    if (!simulation || !ruleLibrary.nextRule(activeFlavor)) {

        return false;

    }



    const bool applied = ruleLibrary.applyCurrentRule(*simulation, activeFlavor);

    if (applied) {

        gridWidth = simulation->width();

        gridHeight = simulation->height();

        if (const CaWorldInit* init = ruleLibrary.currentInit(activeFlavor)) {

            lastWorldInit = *init;

            worldInitDirty = false;

        }

        else {

            lastWorldInit.reset();

            worldInitDirty = false;

        }

    }

    return applied;

}



bool CaSimulationController::prevSavedRule()

{

    if (!simulation || !ruleLibrary.prevRule(activeFlavor)) {

        return false;

    }



    const bool applied = ruleLibrary.applyCurrentRule(*simulation, activeFlavor);

    if (applied) {

        gridWidth = simulation->width();

        gridHeight = simulation->height();

        if (const CaWorldInit* init = ruleLibrary.currentInit(activeFlavor)) {

            lastWorldInit = *init;

            worldInitDirty = false;

        }

        else {

            lastWorldInit.reset();

            worldInitDirty = false;

        }

    }

    return applied;

}



bool CaSimulationController::nextSavedInit()

{

    if (!simulation || !ruleLibrary.nextInit(*simulation, activeFlavor)) {

        return false;

    }



    if (const CaWorldInit* init = ruleLibrary.currentInit(activeFlavor)) {

        lastWorldInit = *init;

        worldInitDirty = false;

    }

    else {

        lastWorldInit.reset();

        worldInitDirty = true;

    }

    return true;

}



bool CaSimulationController::prevSavedInit()

{

    if (!simulation || !ruleLibrary.prevInit(*simulation, activeFlavor)) {

        return false;

    }



    if (const CaWorldInit* init = ruleLibrary.currentInit(activeFlavor)) {

        lastWorldInit = *init;

        worldInitDirty = false;

    }

    else {

        lastWorldInit.reset();

        worldInitDirty = true;

    }

    return true;

}



bool CaSimulationController::restoreHistoryStep(int stepsAgo)

{

    if (!simulation || !supportsRuntimeHistory()) {

        return false;

    }



    std::vector<char> cells;

    int w = 0;

    int h = 0;

    if (!history.getSnapshot(stepsAgo, cells, w, h)) {

        return false;

    }



    simulation->restoreCells(cells);

    markWorldEdited();

    return true;

}

