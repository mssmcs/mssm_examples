#include "CaGridPanel.h"

CaGridPanel::CaGridPanel(LayoutBase::Private privateTag,
                         LayoutContext* context,
                         CaSimulationController* controllerIn,
                         CaGridView* gridViewIn)
    : LayoutBase{context}
    , controller{controllerIn}
    , gridView{gridViewIn}
    , bound{400, 2000, 200, 2000}
{
    setName("grid");
    setParentsOfChildren();
}

void CaGridPanel::editCellAt(const MouseEvt& evt)
{
    if (!controller || !controller->sim()) {
        return;
    }

    const Vec2d local{evt.pos.x - thisRect().pos.x, evt.pos.y - thisRect().pos.y};
    int gx = 0;
    int gy = 0;
    if (!gridView->screenToGrid(local.x, local.y, width, height, gx, gy)) {
        return;
    }

    auto* sim = controller->sim();
    sim->set(gx, gy, sim->get(gx, gy) ? 0 : 1);
    controller->markWorldEdited();
    gridView->refresh();
    context->setNeedsPaint();
}

void CaGridPanel::draw(const PropertyBag& parentProps, mssm::Canvas2d& g)
{
    if (gridView && controller && controller->sim()) {
        gridView->refresh();
        const auto* sim = controller->sim();
        const CaGridViewport vp = computeGridViewport(width, height, sim->width(), sim->height());
        const Vec2d pos{thisRect().upperLeft().x + vp.offsetX, thisRect().upperLeft().y + vp.offsetY};
        g.image(pos, vp.drawW, vp.drawH, gridView->getImage());
    }
}

SizeBound2d CaGridPanel::getBound(const PropertyBag& parentProps)
{
    return bound;
}

void CaGridPanel::resize(const PropertyBag& parentProps, const RectI& rect)
{
    setRect(rect);
}

void CaGridPanel::foreachChildImpl(std::function<void(LayoutBase*)> f,
                                   ForeachContext context,
                                   bool includeOverlay,
                                   bool includeCollapsed)
{
}

LayoutBase::EvtRes CaGridPanel::onMouse(const PropertyBag& parentProps,
                                        MouseEventReason reason,
                                        const MouseEvt& evt)
{
    switch (evt.action) {
    case MouseEvt::Action::press:
        if (evt.button == mssm::MouseButton::Left) {
            dragging = true;
            grabMouse();
            editCellAt(evt);
            return EvtRes::consumed;
        }
        break;
    case MouseEvt::Action::drag:
        if (dragging && hasDragFocus()) {
            editCellAt(evt);
            return EvtRes::consumed;
        }
        break;
    case MouseEvt::Action::release:
        if (hasDragFocus()) {
            dragging = false;
            releaseMouse();
            return EvtRes::consumed;
        }
        break;
    default:
        break;
    }

    return EvtRes::propagate;
}
