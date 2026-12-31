#ifndef CAMERACONTROL_H
#define CAMERACONTROL_H

#include "graphics3d.h"
#include "mouseinteraction.h"

class CameraControl
{
private:
    mssm::Graphics3d& g;
    mssm::CameraParams cParams;
    MouseInteraction leftHandler{mssm::MouseButton::Left};
    MouseInteraction middleHandler{mssm::MouseButton::Middle};
    MouseInteraction rightHandler{mssm::MouseButton::Right};
public:
    CameraControl(mssm::Graphics3d& g);
    const mssm::CameraParams& params() const { return cParams; }
    void update(mssm::EventSource& evt);
    void onLeftDrag(Vec2d start, Vec2d total, Vec2d delta);
    void onMiddleDrag(Vec2d start, Vec2d total, Vec2d delta);
    void onRightDrag(Vec2d start, Vec2d total, Vec2d delta);
};



#endif // CAMERACONTROL_H
