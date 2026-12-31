#include "buildLayout.h"

#include "CaGridPanel.h"
#include "CaLibraryPanel.h"
#include "CaStatusPanel.h"
#include "IAutomatonSimulation.h"
#include "layoutcontainers.h"

#include <string>

namespace {

void growLastChild(LayoutStacked* stack)
{
    stack->growIdx = stack->numChildren() - 1;
}

void growSecondChild(LayoutStacked* stack)
{
    if (stack->numChildren() >= 2) {
        stack->growIdx = 1;
    }
}

LayoutHelper::Builder makeToolbar(CaAppState* state)
{
    using namespace LayoutHelper;

    return HStack{
        Button{"Run/Pause", [state](int, bool) {
            state->controller.toggleRunning();
            state->refreshGrid();
        }},
        Button{"Step", [state](int, bool) {
            state->controller.stepOnce();
            state->refreshGrid();
        }},
        Button{"Random World", [state](int, bool) {
            state->controller.randomizeWorld();
            state->refreshGrid();
        }},
        Button{"Random Rules", [state](int, bool) {
            state->controller.randomizeRules();
            state->refreshGrid();
        }},
        Button{"Save Rule", [state](int, bool) {
            state->controller.saveCurrentRule();
        }},
        Button{"Prev Rule", [state](int, bool) {
            state->controller.prevSavedRule();
            state->refreshGrid();
        }},
        Button{"Next Rule", [state](int, bool) {
            state->controller.nextSavedRule();
            state->refreshGrid();
        }},
        Button{"Prev Init", [state](int, bool) {
            state->controller.prevSavedInit();
            state->refreshGrid();
        }},
        Button{"Next Init", [state](int, bool) {
            state->controller.nextSavedInit();
            state->refreshGrid();
        }},
        Button{"Slower", [state](int, bool) {
            state->controller.adjustSpeed(-2.0);
        }},
        Button{"Faster", [state](int, bool) {
            state->controller.adjustSpeed(2.0);
        }},
        Button{"Life 3x3", [state](int, bool) {
            state->controller.setFlavor(SimulationFlavor::Life3);
            state->refreshGrid();
        }},
        Button{"Block 4x4", [state](int, bool) {
            state->controller.setFlavor(SimulationFlavor::Block44);
            state->refreshGrid();
        }},
        Button{"History -1", [state](int, bool) {
            if (state->controller.supportsRuntimeHistory()) {
                state->controller.restoreHistoryStep(0);
                state->refreshGrid();
            }
        }},
    };
}

} // namespace

LayoutHelper::Builder buildCaLayout(CaAppState* state)
{
    using namespace LayoutHelper;

    return VStack{
        LayoutConfig<LayoutStacked>{growSecondChild},
        {Wrapper{[state](LayoutContext* context) {
             return CaStatusPanel::make(context, &state->controller);
         }},
         HSplit{
             Wrapper{[state](LayoutContext* context) {
                 return CaLibraryPanel::make(context, state);
             }},
             VStack{
                 LayoutConfig<LayoutStacked>{growLastChild},
                 {makeToolbar(state),
                  Wrapper{[state](LayoutContext* context) {
                      return CaGridPanel::make(context, &state->controller, state->gridView);
                  }}}}}}};
}
