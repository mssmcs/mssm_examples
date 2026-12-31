#ifndef CA_APP_STATE_H
#define CA_APP_STATE_H

#include "CaGridView.h"
#include "CaSimulationController.h"

struct CaAppState
{
    CaSimulationController controller;
    CaGridView* gridView{nullptr};

    void refreshGrid()
    {
        if (gridView) {
            gridView->bind(controller.sim());
            gridView->refresh();
        }
    }
};

#endif // CA_APP_STATE_H
