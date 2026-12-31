#ifndef I_AUTOMATON_SIMULATION_H
#define I_AUTOMATON_SIMULATION_H

#include "SimulationFlavor.h"
#include "color.h"

#include <cstdint>
#include <vector>

struct CaWorldInit;

class IAutomatonSimulation
{
public:
    virtual ~IAutomatonSimulation() = default;

    virtual SimulationFlavor flavorId() const = 0;
    virtual const char* displayName() const = 0;

    virtual int width() const = 0;
    virtual int height() const = 0;

    virtual char get(int x, int y) const = 0;
    virtual void set(int x, int y, char value) = 0;

    virtual bool isToroidal() const = 0;
    virtual void setToroidal(bool toroidal) = 0;
    virtual void resizeGrid(int width, int height) = 0;

    virtual void step() = 0;
    virtual void randomizeWorld() = 0;
    virtual void applyWorldInit(const CaWorldInit& init) = 0;
    virtual void randomizeRules() = 0;
    virtual void randomizeRulesForBand(int band, bool symmetric) = 0;
    virtual bool supportsRuleRandomize() const = 0;

    virtual void fillColors(mssm::Color* pixels, int pixelCount) const = 0;

    virtual void captureCells(std::vector<char>& out) const = 0;
    virtual void restoreCells(const std::vector<char>& cells) = 0;
};

#endif // I_AUTOMATON_SIMULATION_H
