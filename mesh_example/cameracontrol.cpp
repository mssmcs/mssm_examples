
#include "cameracontrol.h"

using namespace mssm;
using namespace std;

CameraControl::CameraControl(Graphics3d &g)
    : g{g}
{
    leftHandler.onDrag = [this, &g](Vec2d start, Vec2d total, Vec2d delta, ModKey mods) {
        cParams.OrbitHoriz(delta.x * 0.01);
        cParams.OrbitVert(delta.y * 0.01);
    };

    middleHandler.onDrag = [this, &g](Vec2d start, Vec2d total, Vec2d delta, ModKey mods) {
        cParams.Pan({-delta.x, delta.y}, g.width());
    };

    rightHandler.onDrag = [this, &g](Vec2d start, Vec2d total, Vec2d delta, ModKey mods) {
        g.println("Right {} {} {}", start, total, delta);
        if (hasModifier(mods, ModKey::Shift)) {
            cParams.Roll(delta.x * 0.01);
        } else {
            cParams.Yaw(-delta.x * 0.01);
            cParams.Pitch(-delta.y * 0.01);
        }
    };
}



void CameraControl::update(mssm::EventSource &evt)
{
    for (const Event& e : evt.events()) {
        switch (e.evtType) {
        case mssm::EvtType::MouseWheel:
        {
            double scrollAmount = e.arg;
            double zoomFactor = pow(1.1, -scrollAmount);
            cParams.Zoom(zoomFactor);
        }
        break;
        case mssm::EvtType::KeyPress:
        {
            if (e.key() == 'C') {
                cParams.Frame({0,0,0}, 1);
            }
        }
        break;
        default:
            break;
        }
    }

    leftHandler.update(evt);
    middleHandler.update(evt);
    rightHandler.update(evt);
}
