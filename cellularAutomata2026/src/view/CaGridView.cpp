#include "CaGridView.h"

#include <algorithm>
#include <cmath>

CaGridViewport computeGridViewport(int panelW, int panelH, int gridW, int gridH)
{
    CaGridViewport vp;
    if (panelW <= 0 || panelH <= 0 || gridW <= 0 || gridH <= 0) {
        return vp;
    }

    const double scale = std::min(static_cast<double>(panelW) / gridW,
                                  static_cast<double>(panelH) / gridH);
    vp.drawW = gridW * scale;
    vp.drawH = gridH * scale;
    vp.offsetX = (panelW - vp.drawW) * 0.5;
    vp.offsetY = (panelH - vp.drawH) * 0.5;
    return vp;
}

CaGridView::CaGridView(mssm::ImageLoader& loader)
    : image{loader, 8, 8, mssm::Color::BLACK(), true}
{
}

void CaGridView::refresh()
{
    if (!simulation) {
        return;
    }

    const int w = simulation->width();
    const int h = simulation->height();
    if (image.width() != w || image.height() != h) {
        image.set(w, h, mssm::Color::BLACK(), true);
    }

    simulation->fillColors(image.pixels(), w * h);
    image.updatePixels();
}

bool CaGridView::screenToGrid(double sx, double sy, int panelW, int panelH, int& gx, int& gy) const
{
    if (!simulation || panelW <= 0 || panelH <= 0) {
        return false;
    }

    const int gw = simulation->width();
    const int gh = simulation->height();
    const CaGridViewport vp = computeGridViewport(panelW, panelH, gw, gh);
    if (vp.drawW <= 0.0 || vp.drawH <= 0.0) {
        return false;
    }

    if (sx < vp.offsetX || sy < vp.offsetY
        || sx >= vp.offsetX + vp.drawW || sy >= vp.offsetY + vp.drawH) {
        return false;
    }

    gx = static_cast<int>((sx - vp.offsetX) * gw / vp.drawW);
    gy = static_cast<int>((sy - vp.offsetY) * gh / vp.drawH);
    gx = std::max(0, std::min(gw - 1, gx));
    gy = std::max(0, std::min(gh - 1, gy));
    return true;
}
