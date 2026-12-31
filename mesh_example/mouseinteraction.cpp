
#include "mouseinteraction.h"

using namespace mssm;

void MouseInteraction::update(mssm::EventSource &evtSrc)
{
    for (const Event &e : evtSrc.events()) {
        switch (e.evtType) {
        case mssm::EvtType::MousePress:
            if (e.mouseButton() == button) {
                state = MouseInteractionState::press;
                pressPos = e.mousePos();
                lastPos = e.mousePos();
                deltaPos = {0, 0};
                if (onPress) {
                    onPress(pressPos, e.mods);
                }
            }
            break;
        case mssm::EvtType::MouseRelease:
            if (e.mouseButton() == button) {
                Vec2d currPos = e.mousePos();

                if (state == MouseInteractionState::drag) {
                    // drag finished!

                    Vec2d totalDisplacement = currPos - pressPos;
                    Vec2d deltaPos = currPos - lastPos;
                    lastPos = currPos;
                    if (onDragEnd) {
                        onDragEnd(currPos, totalDisplacement, deltaPos, e.mods);
                    }
                }
                state = MouseInteractionState::release;
                if (onRelease) {
                    onRelease(currPos, e.mods);
                }
            }
            break;
        case mssm::EvtType::MouseMove:
            if (state == MouseInteractionState::press) {
                state = MouseInteractionState::move;
            }

            if (state == MouseInteractionState::move && evtSrc.maxDragDistance(button) > 10) {
                state = MouseInteractionState::drag;
            }

            if (state == MouseInteractionState::drag) {
                Vec2d currPos = e.mousePos();
                Vec2d totalDisplacement = currPos - pressPos;
                Vec2d deltaPos = currPos - lastPos;
                lastPos = currPos;
                if (onDrag) {
                    onDrag(e.mousePos(), totalDisplacement, deltaPos, e.mods);
                }
            }
            break;
        case mssm::EvtType::MouseWheel:
        case mssm::EvtType::KeyPress:
        case mssm::EvtType::KeyRepeat:
        case mssm::EvtType::KeyRelease:
        case mssm::EvtType::MusicEvent:
        case mssm::EvtType::WindowResize:
            // Ignore
            break;
        }
    }
}

