#ifndef CA_STATUS_PANEL_H
#define CA_STATUS_PANEL_H

#include "CaSimulationController.h"
#include "layoutcore.h"

class CaStatusPanel : public LayoutBase
{
    CaSimulationController* controller{};
    SizeBound2d bound{{0, 10000}, {28, 32}};

public:
    CaStatusPanel(LayoutBase::Private privateTag, LayoutContext* context, CaSimulationController* controllerIn);

    static std::shared_ptr<CaStatusPanel> make(LayoutContext* context, CaSimulationController* controllerIn)
    {
        return std::make_shared<CaStatusPanel>(LayoutBase::Private{}, context, controllerIn);
    }

    std::string getTypeStr() const override { return "CaStatusPanel"; }
    void draw(const PropertyBag& parentProps, mssm::Canvas2d& g) override;
    SizeBound2d getBound(const PropertyBag& parentProps) override;
    void resize(const PropertyBag& parentProps, const RectI& rect) override;
    void foreachChildImpl(std::function<void(LayoutBase*)> f,
                          ForeachContext context,
                          bool includeOverlay,
                          bool includeCollapsed) override;
};

#endif // CA_STATUS_PANEL_H
