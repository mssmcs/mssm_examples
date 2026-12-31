#ifndef CA_SIMULATION_CONTROLLER_H

#define CA_SIMULATION_CONTROLLER_H



#include "CaGridDefaults.h"
#include "CaRuleLibrary.h"

#include "CaWorldInit.h"

#include "IAutomatonSimulation.h"

#include "RingBufferWorldHistory.h"



#include <chrono>

#include <memory>

#include <optional>

#include <random>



class CaSimulationController

{

    std::unique_ptr<IAutomatonSimulation> simulation;

    RingBufferWorldHistory history;

    CaRuleLibrary ruleLibrary;

    SimulationFlavor activeFlavor{SimulationFlavor::Block44};

    int gridWidth{kDefaultBlock44GridSize};

    int gridHeight{kDefaultBlock44GridSize};



    bool running{true};

    double stepsPerSecond{8.0};

    std::chrono::steady_clock::time_point lastTick{};

    double stepAccumulator{0.0};



    std::optional<CaWorldInit> lastWorldInit;

    bool worldInitDirty{false};



    void applyStartupState(SimulationFlavor flavor);

    void recreateSimulation(SimulationFlavor flavor, int width, int height);

    static uint64_t ephemeralSeed();



public:

    CaSimulationController();



    IAutomatonSimulation* sim() { return simulation.get(); }

    const IAutomatonSimulation* sim() const { return simulation.get(); }



    SimulationFlavor flavor() const { return activeFlavor; }

    void setFlavor(SimulationFlavor flavor);



    bool isRunning() const { return running; }

    void setRunning(bool run) { running = run; }

    void toggleRunning() { running = !running; }



    double getStepsPerSecond() const { return stepsPerSecond; }

    void setStepsPerSecond(double sps) { stepsPerSecond = sps; }

    void adjustSpeed(double delta) { stepsPerSecond = std::max(0.5, stepsPerSecond + delta); }



    void stepOnce();

    void tick(std::chrono::steady_clock::time_point now);



    void randomizeWorld();

    void applySmallRandomWorld();

    void applySymmetricWorldD4();

    void applySymmetricWorldC4();

    void toggleToroidal();

    void markWorldEdited();



    void randomizeRules();

    void startRandomCandidate(int band, bool symmetric, bool ctrlDown);



    bool supportsRuntimeHistory() const { return activeFlavor == SimulationFlavor::Life3; }



    bool saveCurrentRule();

    bool nextSavedRule();

    bool prevSavedRule();

    bool nextSavedInit();

    bool prevSavedInit();

    int savedRuleCount() const { return ruleLibrary.entryCount(activeFlavor); }

    int savedRuleIndex() const { return ruleLibrary.currentRuleIndex(activeFlavor); }

    int savedInitCount() const { return ruleLibrary.initCount(activeFlavor); }

    int savedInitIndex() const { return ruleLibrary.initIndex(activeFlavor); }

    bool isToroidal() const;

    bool selectSavedRuleAt(int index);

    bool selectSavedInitAt(int initIndex);



    CaRuleLibrary& rules() { return ruleLibrary; }

    const CaRuleLibrary& rules() const { return ruleLibrary; }



    IWorldHistory& worldHistory() { return history; }

    const IWorldHistory& worldHistory() const { return history; }



    bool restoreHistoryStep(int stepsAgo);



    const std::optional<CaWorldInit>& lastAppliedInit() const { return lastWorldInit; }

};



#endif // CA_SIMULATION_CONTROLLER_H

