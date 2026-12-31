#ifndef CA_GRID_VIEW_H
#define CA_GRID_VIEW_H

#include "IAutomatonSimulation.h"
#include "image.h"

struct CaGridViewport {
    double offsetX{0.0};
    double offsetY{0.0};
    double drawW{0.0};
    double drawH{0.0};
};

CaGridViewport computeGridViewport(int panelW, int panelH, int gridW, int gridH);

class CaGridView
{
    mssm::Image image;
    const IAutomatonSimulation* simulation{nullptr};

public:
    explicit CaGridView(mssm::ImageLoader& loader);

    mssm::Image& getImage() { return image; }
    const mssm::Image& getImage() const { return image; }

    void bind(const IAutomatonSimulation* sim) { simulation = sim; }
    void refresh();

    bool screenToGrid(double sx, double sy, int panelW, int panelH, int& gx, int& gy) const;
};

#endif // CA_GRID_VIEW_H
