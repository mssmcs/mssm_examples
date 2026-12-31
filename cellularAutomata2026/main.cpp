#include "graphics.h"

#include "layoutmanager.h"

#include "windowlayoutcontext.h"

#include "buildLayout.h"

#include "CaAppState.h"

#include "CaRuleRandomBands.h"



#include <chrono>



using namespace mssm;



int main()

{

    Graphics g("Cellular Automata 2026", 1024, 768);



    CaAppState appState;

    CaGridView gridView{g};

    appState.gridView = &gridView;

    appState.refreshGrid();



    WindowLayoutContext context(*g.getWindow(), g, FontInfo{FontFace::Roboto, 20});

    LayoutManager windowLayout(&context, buildCaLayout(&appState));



    while (g.draw()) {

        if (!g.isDrawable()) {

            continue;

        }



        if (g.onKeyPress(Key::Space)) {

            appState.controller.toggleRunning();

        }

        if (g.onKeyPress('R')) {

            if (g.isCtrlKeyPressed() && g.isShiftKeyPressed()) {

                appState.controller.applySymmetricWorldC4();

            }

            else if (g.isCtrlKeyPressed()) {

                appState.controller.applySymmetricWorldD4();

            }

            else if (g.isShiftKeyPressed()) {

                appState.controller.applySmallRandomWorld();

            }

            else {

                appState.controller.randomizeWorld();

            }

            appState.refreshGrid();

        }

        if (g.onKeyPress('T')) {

            appState.controller.toggleToroidal();

            appState.refreshGrid();

        }

        {

            static const int bandKeys[] = {

                '0', '1', '2', '3', '4', '5', '6', '7', '8', '9',

                ')', '!', '@', '#', '$', '%', '^', '&', '*', '(',

                '-', '_',

            };

            for (int key : bandKeys) {

                if (g.onKeyPress(key)) {

                    const int band = bandFromDigitKey(key);

                    if (band >= 0) {

                        appState.controller.startRandomCandidate(

                            band, !g.isShiftKeyPressed(), g.isCtrlKeyPressed());

                        appState.refreshGrid();

                    }

                    break;

                }

            }

        }

        if (g.onKeyPress('S')) {

            appState.controller.saveCurrentRule();

        }

        if (g.onKeyPress(Key::Left)) {

            if (g.isShiftKeyPressed()) {

                appState.controller.prevSavedInit();

            }

            else {

                appState.controller.prevSavedRule();

            }

            appState.refreshGrid();

        }

        if (g.onKeyPress(Key::Right)) {

            if (g.isShiftKeyPressed()) {

                appState.controller.nextSavedInit();

            }

            else {

                appState.controller.nextSavedRule();

            }

            appState.refreshGrid();

        }



        appState.controller.tick(std::chrono::steady_clock::now());

        appState.refreshGrid();



        windowLayout.draw(*g.getWindow(), g);

    }



    return 0;

}

