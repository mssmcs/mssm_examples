#include "CaStatusPanel.h"

#include "SimulationFlavor.h"

#include "rectdraw.h"

#include <cmath>
#include <sstream>

namespace {

constexpr mssm::Color kBarBg{40, 44, 52};
constexpr mssm::Color kText{220, 220, 220};

const FontInfo& statusFont()
{
    static const FontInfo font{FontFace::Roboto, 16};
    return font;
}

const char* flavorLabel(SimulationFlavor flavor)
{
    return flavor == SimulationFlavor::Life3 ? "Life 3x3" : "Block 4x4";
}

} // namespace

CaStatusPanel::CaStatusPanel(LayoutBase::Private privateTag,
                             LayoutContext* context,
                             CaSimulationController* controllerIn)
    : LayoutBase{context}
    , controller{controllerIn}
{
    setName("status");
    setParentsOfChildren();
}

void CaStatusPanel::draw(const PropertyBag& parentProps, mssm::Canvas2d& g)
{
    if (!controller) {
        return;
    }

    drawRect(g, thisRect(), mssm::TRANSPARENT, kBarBg);

    std::ostringstream oss;
    oss << flavorLabel(controller->flavor());
    oss << "  |  Toroidal: " << (controller->isToroidal() ? "ON" : "OFF");
    oss << "  |  " << (controller->isRunning() ? "Running" : "Paused");
    oss << "  |  " << static_cast<int>(std::lround(controller->getStepsPerSecond())) << " steps/s";

    const int ruleCount = controller->savedRuleCount();
    const int ruleIndex = controller->savedRuleIndex();
    if (ruleCount > 0 && ruleIndex >= 0) {
        oss << "  |  Rule " << (ruleIndex + 1) << "/" << ruleCount;
        const int initCount = controller->savedInitCount();
        if (initCount > 0) {
            oss << "  Init " << (controller->savedInitIndex() + 1) << "/" << initCount;
        }
    }

    const Vec2d pos{static_cast<double>(thisRect().pos.x + 8),
                    static_cast<double>(thisRect().pos.y + thisRect().height / 2)};
    g.text(pos, statusFont(), oss.str(), kText, HAlign::left, VAlign::center);
}

SizeBound2d CaStatusPanel::getBound(const PropertyBag& parentProps)
{
    return bound;
}

void CaStatusPanel::resize(const PropertyBag& parentProps, const RectI& rect)
{
    setRect(rect);
}

void CaStatusPanel::foreachChildImpl(std::function<void(LayoutBase*)> f,
                                     ForeachContext context,
                                     bool includeOverlay,
                                     bool includeCollapsed)
{
}
