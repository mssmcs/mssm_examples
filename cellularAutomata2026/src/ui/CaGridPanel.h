#ifndef CA_GRID_PANEL_H
#define CA_GRID_PANEL_H

#include "CaGridView.h"
#include "CaSimulationController.h"
#include "layoutcore.h"

class CaGridPanel : public LayoutBase
{
    CaSimulationController* controller{};
    CaGridView* gridView{};
    SizeBound2d bound;
    bool dragging{false};

    void editCellAt(const MouseEvt& evt);

public:
    CaGridPanel(LayoutBase::Private privateTag,
                LayoutContext* context,
                CaSimulationController* controllerIn,
                CaGridView* gridViewIn);

    static std::shared_ptr<CaGridPanel> make(LayoutContext* context,
                                             CaSimulationController* controllerIn,
                                             CaGridView* gridViewIn)
    {
        return std::make_shared<CaGridPanel>(LayoutBase::Private{}, context, controllerIn, gridViewIn);
    }

    std::string getTypeStr() const override { return "CaGridPanel"; }
    void draw(const PropertyBag& parentProps, mssm::Canvas2d& g) override;
    SizeBound2d getBound(const PropertyBag& parentProps) override;
    void resize(const PropertyBag& parentProps, const RectI& rect) override;
    void foreachChildImpl(std::function<void(LayoutBase*)> f,
                          ForeachContext context,
                          bool includeOverlay,
                          bool includeCollapsed) override;
    EvtRes onMouse(const PropertyBag& parentProps, MouseEventReason reason, const MouseEvt& evt) override;
};

#endif // CA_GRID_PANEL_H
