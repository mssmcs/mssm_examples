#ifndef CA_LIBRARY_PANEL_H
#define CA_LIBRARY_PANEL_H

#include "CaAppState.h"
#include "layoutcontainers.h"
#include "layoutcore.h"
#include "layoutscroll.h"

class CaLibraryPanel : public LayoutBase
{
    CaAppState* appState{};
    LayoutPtr scroll;
    std::shared_ptr<LayoutStacked> stack;
    SizeBound2d bound{{220, 420}, {100, 10000}};

    struct SyncKey
    {
        SimulationFlavor flavor{SimulationFlavor::Block44};
        int entryCount{-1};
        int ruleIndex{-2};
        int initIndex{-1};
    };

    SyncKey lastSync{};

    void syncOutline();

public:
    CaLibraryPanel(LayoutBase::Private privateTag, LayoutContext* context, CaAppState* state);

    static std::shared_ptr<CaLibraryPanel> make(LayoutContext* context, CaAppState* state)
    {
        return std::make_shared<CaLibraryPanel>(LayoutBase::Private{}, context, state);
    }

    std::string getTypeStr() const override { return "CaLibraryPanel"; }
    void draw(const PropertyBag& parentProps, mssm::Canvas2d& g) override;
    SizeBound2d getBound(const PropertyBag& parentProps) override;
    void resize(const PropertyBag& parentProps, const RectI& rect) override;
    void foreachChildImpl(std::function<void(LayoutBase*)> f,
                          ForeachContext context,
                          bool includeOverlay,
                          bool includeCollapsed) override;
};

#endif // CA_LIBRARY_PANEL_H
