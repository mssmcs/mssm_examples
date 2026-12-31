#ifndef MOUSEINTERACTION_H
#define MOUSEINTERACTION_H

#include "vec2d.h"
#include "windowevents.h"
#include <functional>

enum class MouseInteractionState {
    move,
    drag,
    press,
    release,
};

class MouseInteraction {
public:
    mssm::MouseButton button;
    MouseInteractionState state;
    Vec2d lastPos;
    Vec2d pressPos;
    Vec2d deltaPos;
    std::function<void(Vec2d, mssm::ModKey)> onPress{nullptr};   // onPress(currentPos);
    std::function<void(Vec2d, mssm::ModKey)> onRelease{nullptr}; // onRelease(currentPos)
    std::function<void(Vec2d, Vec2d, Vec2d, mssm::ModKey)> onDrag{nullptr}; // onDrag(currentPos, totalDisplacement, incrementalDisplacement)
    std::function<void(Vec2d, Vec2d, Vec2d, mssm::ModKey)> onDragEnd{nullptr}; // onDrag(currentPos, totalDisplacement, incrementalDisplacement)
    std::function<void(Vec2d, double, mssm::ModKey)> onScroll{nullptr};  // onScroll(currentPos, double delta);

public:
    MouseInteraction(mssm::MouseButton button) : button{button} {}
    void update(mssm::EventSource& evt);
};


#endif // MOUSEINTERACTION_H
