
#include "graphics.h"
#include "layouthelper.h"
#include "layoutmanager.h"
#include "windowlayoutcontext.h"

using namespace std;
using namespace mssm;





using namespace std;

LayoutHelper::Builder createLayout()
{
    using namespace LayoutHelper;
    auto builder1 = Grid{{"This", "is"}, {"A", "Test"}} / light(GREEN);
    auto builder = builder1
                   | dark(CYAN)
                         / Scroll{VStack{Button("Button 1"),
                                         Button("Button 2"),
                                         Slider{true},
                                         Slider{false},
                                         Button("Button 4"),
                                         "Hello World",
                                         "is"}}
                         / light(RED)
                   | "Silly" / Slider{true} / PURPLE / Slider{false};

    //Builder builder =  HSplit(VSplit("PURPLE",VSplit(dark(PURPLE),dark(GREEN))), HSplit(light(PURPLE), CYAN));

    return builder;
}

LayoutHelper::Builder createLayout2()
{
    using namespace LayoutHelper;

    auto builder = VStack{HStack{PURPLE, GREEN}, BLUE, YELLOW};

    return builder;
}

LayoutHelper::Builder createFlyout()
{
    return  [](LayoutContext* context) {
        return LayoutFlyout::make(context, LayoutLabel::make(context, "Hello"), LayoutLabel::make(context, "Flyout")); };

}

namespace {

void growLastChild(LayoutStacked* stack)
{
    stack->growIdx = stack->numChildren() - 1;
}

void stretchStackChildren(LayoutStacked* stack)
{
    stack->justify = Justify::stretch;
}

LayoutHelper::Builder menusTab()
{
    using namespace LayoutHelper;

    auto pastelsMenu = VMenu{item("Cyan", Panel{CYAN}),
                             item("Purple", Panel{PURPLE}),
                             item("Pink", Panel{PINK})};
    auto paletteMenu = VMenu{item("Green", Panel{GREEN}),
                             item("Blue", Panel{BLUE}),
                             item("Pastels", pastelsMenu)};

    return VStack{LayoutConfig<LayoutStacked>{growLastChild},
                  {Panel{RED},
                   HMenu{item("Palette", paletteMenu),
                         item("Options", Panel{BLUE}),
                         item("Help", Panel{YELLOW})},
                   Panel{BLUE}}};
}

LayoutHelper::Builder gridTab()
{
    using namespace LayoutHelper;
    return VStack{LayoutConfig<LayoutStacked>{stretchStackChildren},
                  {Grid{{"This", "is"}, {"A", "Test"}},
                   Panel{MAGENTA},
                   Slider{true},
                   Panel{PURPLE}}};
}

LayoutHelper::Builder splitTab()
{
    using namespace LayoutHelper;
    return HSplit(VSplit(VStack{Expander{"Expander Header", "Hello Expanded"s},
                                Expander{"Expander Header", "Hello Expanded"s},
                                Expander{"Expander Header", "Hello Expanded"s}},
                       VSplit(createFlyout(), dark(GREEN))),
                HSplit(light(PURPLE), CYAN));
}

LayoutHelper::Builder scrollTab()
{
    using namespace LayoutHelper;
    return Scroll{VStack{Button("Button 1"),
                         Button("Button 2"),
                         Slider{true},
                         Slider{false},
                         Button("Button 4"),
                         "Hello World",
                         "is"s}};
}

} // namespace

LayoutHelper::Builder createLayout3()
{
    using namespace LayoutHelper;
    return HTabs{tab("Menus", menusTab()),
                 tab("Grid", gridTab()),
                 tab("Split", splitTab()),
                 tab("Scroll", scrollTab())};
}

#include "svg.h"
#include "paths.h"


int main()
{
    Graphics g("Testing", 1024, 768);

    WindowLayoutContext context(*g.getWindow(), g, FontInfo{FontFace::Roboto, 26});

    // IconDrawer iconDrawer(g);

    Svg svg(Paths::findAsset("Material\\svg\\check_box_24dp_5F6368_FILL0_wght400_GRAD0_opsz24.svg"));

    LayoutManager windowLayout(&context, createLayout3());

    while (g.draw()) {
        if (!g.isDrawable()) {
            continue;
        }

        int idx = 0;

        // iconDrawer.drawIcon(IconId::checkboxEmpty, {100,100+50*idx++}, YELLOW, RED);
        // iconDrawer.drawIcon(IconId::checkboxFilled, {100,100+50*idx++}, YELLOW, RED);
        // iconDrawer.drawIcon(IconId::radioEmpty, {100,100+50*idx++}, YELLOW, RED);
        // iconDrawer.drawIcon(IconId::radioFilled, {100,100+50*idx++}, YELLOW, RED);
        // iconDrawer.drawIcon(IconId::toggleClosed, {100,100+50*idx++}, YELLOW, RED);
        // iconDrawer.drawIcon(IconId::toggleOpen, {100,100+50*idx++}, YELLOW, RED);
        windowLayout.draw(*g.getWindow(), g);

        // std::vector<Vec2d> pts{{50,400},{150,400},{100, 350},{75,300},{50, 350}};

        // std::reverse(pts.begin(), pts.end());

        // g.polygon(pts, RED, GREEN);

    }

    return 0;
}
