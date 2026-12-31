#include "CaLibraryPanel.h"

#include "CaSimulationController.h"
#include "SimulationFlavor.h"

#include "layoutadapter.h"
#include "layoutbutton.h"
#include "layoutlabel.h"

#include <sstream>
#include <utility>

namespace {

constexpr mssm::Color kPanelBg{32, 36, 44};
constexpr mssm::Color kHeaderBg{48, 52, 62};
constexpr mssm::Color kInitGroupBg{28, 32, 40};
constexpr mssm::Color kSelectedRule{60, 80, 110, 200};
constexpr mssm::Color kSelectedInit{50, 70, 95, 180};
constexpr mssm::Color kBrightText{220, 220, 220};
constexpr mssm::Color kInitText{160, 165, 175};

constexpr int kRuleFontSize = 16;
constexpr int kInitFontSize = 14;
constexpr int kInitGroupIndent = 16;
constexpr int kInitRowIndent = 24;

const char* flavorTitle(SimulationFlavor flavor)
{
    return flavor == SimulationFlavor::Life3 ? "Life 3x3" : "Block 4x4";
}

void styleLabelLeft(std::shared_ptr<LayoutLabel>& label)
{
    label->setHAlign(HAlign::left);
    label->setPadding(Padding{4, 4, 8, 4});
}

std::shared_ptr<LayoutLabel> makeStyledLabel(LayoutContext* context,
                                             const std::string& text,
                                             int fontSize,
                                             mssm::Color textColor,
                                             mssm::Color backgroundColor = mssm::TRANSPARENT)
{
    auto label = LayoutLabel::make(context, text, fontSize);
    styleLabelLeft(label);
    label->textColor = textColor;
    label->backgroundColor = backgroundColor;
    return label;
}

LayoutPtr makeHeaderLabel(LayoutContext* context, const std::string& text)
{
    return makeStyledLabel(context, text, kRuleFontSize, kBrightText, kHeaderBg);
}

LayoutPtr makeRuleButton(LayoutContext* context,
                         CaAppState* state,
                         const std::string& text,
                         bool selected,
                         std::function<void()> action)
{
    auto label = makeStyledLabel(
        context,
        text,
        kRuleFontSize,
        kBrightText,
        selected ? kSelectedRule : mssm::TRANSPARENT);
    auto button = LayoutButton::make(context, label);
    button->setCallback([state, action = std::move(action)](int, bool) {
        action();
        state->refreshGrid();
    });
    return button;
}

LayoutPtr makeInitGroupLabel(LayoutContext* context, int initCount)
{
    std::ostringstream text;
    text << "Inits (" << initCount << ")";
    auto label = makeStyledLabel(context, text.str(), kInitFontSize, kInitText, kInitGroupBg);
    return LayoutAdapterPadded::make(context, label, Padding{0, 0, kInitGroupIndent, 0});
}

LayoutPtr makeInitButton(LayoutContext* context,
                         CaAppState* state,
                         const std::string& text,
                         bool selected,
                         std::function<void()> action)
{
    auto label = makeStyledLabel(
        context,
        text,
        kInitFontSize,
        kInitText,
        selected ? kSelectedInit : mssm::TRANSPARENT);
    auto button = LayoutButton::make(context, label);
    button->setCallback([state, action = std::move(action)](int, bool) {
        action();
        state->refreshGrid();
    });
    return LayoutAdapterPadded::make(context, button, Padding{0, 0, kInitRowIndent, 0});
}

} // namespace

CaLibraryPanel::CaLibraryPanel(LayoutBase::Private privateTag, LayoutContext* context, CaAppState* state)
    : LayoutBase{context}
    , appState{state}
{
    setName("library");
    stack = LayoutStacked::make(context, false, Justify::begin, CrossJustify::stretch, std::vector<LayoutPtr>{});
    scroll = LayoutScroll::make(context, stack);
    setParentsOfChildren();
    syncOutline();
}

void CaLibraryPanel::syncOutline()
{
    if (!appState) {
        return;
    }

    CaSimulationController& controller = appState->controller;
    const SimulationFlavor flavor = controller.flavor();
    const int entryCount = controller.savedRuleCount();
    const int ruleIndex = controller.savedRuleIndex();
    const int initIndex = controller.savedInitIndex();

    const SyncKey key{flavor, entryCount, ruleIndex, initIndex};
    if (key.flavor == lastSync.flavor && key.entryCount == lastSync.entryCount
        && key.ruleIndex == lastSync.ruleIndex && key.initIndex == lastSync.initIndex) {
        return;
    }

    lastSync = key;

    while (stack->numChildren() > 0) {
        stack->removeChild(0);
    }

    const CaRuleLibrary& library = controller.rules();

    if (entryCount <= 0) {
        stack->appendChild(makeHeaderLabel(context, "No saved rules — press S to save"));
    }
    else {
        std::ostringstream header;
        header << flavorTitle(flavor) << " · " << entryCount << " saved";
        stack->appendChild(makeHeaderLabel(context, header.str()));

        for (int rule = 0; rule < entryCount; ++rule) {
            const bool ruleSelected = rule == ruleIndex;
            const int initTotal = library.initCountForEntry(flavor, rule);

            std::ostringstream ruleLine;
            ruleLine << (rule + 1) << ". " << library.entryNote(flavor, rule);
            if (!ruleSelected && initTotal > 1) {
                ruleLine << "  [" << initTotal << " inits]";
            }

            stack->appendChild(makeRuleButton(
                context,
                appState,
                ruleLine.str(),
                ruleSelected,
                [&controller, rule]() { controller.selectSavedRuleAt(rule); }));

            if (ruleSelected && initTotal > 0) {
                stack->appendChild(makeInitGroupLabel(context, initTotal));

                for (int init = 0; init < initTotal; ++init) {
                    const bool initSelected = init == initIndex;
                    std::ostringstream initLine;
                    initLine << (init + 1) << ". " << library.initLabel(flavor, rule, init);

                    stack->appendChild(makeInitButton(
                        context,
                        appState,
                        initLine.str(),
                        initSelected,
                        [&controller, init]() { controller.selectSavedInitAt(init); }));
                }
            }
        }
    }

    stack->traversePreOrder(
        [](LayoutBase* node) { node->setParentsOfChildren(); },
        ForeachContext::other,
        false,
        true);
    context->setNeedsResize();
}

void CaLibraryPanel::draw(const PropertyBag& parentProps, mssm::Canvas2d& g)
{
    syncOutline();
    const Vec2d pos{static_cast<double>(thisRect().pos.x), static_cast<double>(thisRect().pos.y)};
    g.rect(pos, thisRect().width, thisRect().height, mssm::TRANSPARENT, kPanelBg);
    scroll->draw(parentProps, g);
}

SizeBound2d CaLibraryPanel::getBound(const PropertyBag& parentProps)
{
    return bound;
}

void CaLibraryPanel::resize(const PropertyBag& parentProps, const RectI& rect)
{
    setRect(rect);
    scroll->resize(parentProps, rect);
}

void CaLibraryPanel::foreachChildImpl(std::function<void(LayoutBase*)> f,
                                      ForeachContext foreachContext,
                                      bool includeOverlay,
                                      bool includeCollapsed)
{
    f(scroll.get());
}
