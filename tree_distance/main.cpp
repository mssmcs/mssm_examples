// Three trees, and a camera that only moves closer and farther away. It shows how the library draws
// trees with less detail in the distance, without having to walk around.
//
// Hold W or the up arrow to move closer, and S or the down arrow to move away. The mouse wheel does
// the same in small steps. Space moves the camera back and forth by itself. The left and right arrows
// choose which tree is in the middle, and T turns the wind on and off.
//
// F10 opens the graphics settings. "Show detail levels" says which version of each tree is drawn, and
// "Far detail" changes how soon they change.

#include "game3d.h"
#include "graphics3d.h"
#include "settingspanel.h"

#include <algorithm>
#include <cmath>
#include <exception>
#include <format>
#include <fstream>
#include <iostream>
#include <vector>

using namespace std;
using namespace mssm;

constexpr double Nearest = 8; // from the camera to the trees
constexpr double Farthest = 600;
constexpr double Spacing = 14; // between the trees
constexpr double EyeHeight = 3;

// A color between two others. part is 0 for the first one, and 1 for the second one.
Color between(Color a, Color b, double part)
{
    auto mix = [part](int from, int to) { return static_cast<int>(from + (to - from) * part); };
    return Color(mix(a.r, b.r), mix(a.g, b.g), mix(a.b, b.b));
}

// A picture of a clear sky, darker at the top. It also gives a bit of light to what is in the shadow.
Image clearSky(Graphics3d& g)
{
    constexpr int height = 128;
    Image picture(g, 2 * height, height, WHITE, true); // true, because the pixels change
    for (int y = 0; y < height; y++) {
        double up = max(1 - 2.0 * y / height, 0.0); // 1 is straight up, and 0 is the horizon and everything below it
        Color  color = between(Color{195, 220, 235}, Color{70, 130, 200}, sqrt(up));
        for (int x = 0; x < 2 * height; x++) {
            picture.setPixel(x, y, color);
        }
    }
    picture.updatePixels();
    return picture;
}

int main()
{
    try {
        Graphics3d g("Trees from near and far", 1200, 800);
        g.setSky(clearSky(g));
        g.setLightParams({-1500, 1500, 800}, Color{255, 240, 215});
        g.setShadowDistance(200);
        g.setExposure(1.3);

        Object3d ground(Model::floor(g, 2000, 2000, Image(g, "grass.jpg"), 3));
        ground.roughness = 1;

        // In the forest example there are thousands of copies. Here, each kind only has one.
        vector<ModelCopies> trees;
        vector<double>      middles; // how high they are
        for (const char* file : {"oak.glb", "ash.glb", "pine.glb"}) {
            Model        model = Model::load(g, file);
            const double x = (static_cast<double>(trees.size()) - 1) * Spacing;
            middles.push_back(model.size().y / 2);
            trees.emplace_back(model);
            trees.back().add({x, middles.back(), 0});
        }

        int    chosen = 1;
        double lookX = 0;
        double lookY = middles[chosen];
        double distance = 30;
        bool   movesItself = false;
        bool   movesAway = true;
        bool   isWindy = false;

        SettingsPanel settings(g); // F10 opens it

        while (g.draw()) {
            if (!g.isDrawable()) {
                continue; // skip drawing (minimized?)
            }
            const double seconds = min(g.elapsedSeconds(), 0.1);

            // The same part of the distance each second, so it looks equally fast from near and far
            double closer = 0;
            if (g.isKeyPressed('W') || g.isKeyPressed(Key::Up)) {
                closer += 1;
            }
            if (g.isKeyPressed('S') || g.isKeyPressed(Key::Down)) {
                closer -= 1;
            }
            if (g.onKeyPress(Key::Space)) {
                movesItself = !movesItself;
            }
            if (closer != 0) {
                movesItself = false;
            }
            if (movesItself) {
                if (distance >= Farthest) {
                    movesAway = false;
                }
                if (distance <= Nearest) {
                    movesAway = true;
                }
                closer = movesAway ? -1 : 1;
            }
            const double slowly = g.isKeyPressed(Key::LeftShift) ? 0.1 : 0.4;
            distance = clamp(distance * exp(-closer * slowly * seconds - 0.02 * g.getWheelDelta()), Nearest, Farthest);

            if (g.onKeyPress(Key::Left)) {
                chosen = max(chosen - 1, 0);
            }
            if (g.onKeyPress(Key::Right)) {
                chosen = min(chosen + 1, static_cast<int>(trees.size()) - 1);
            }
            if (g.onKeyPress('T')) {
                isWindy = !isWindy;
            }
            g.setWind(isWindy ? Vec3d{4, 0, 2} : Vec3d{0, 0, 0});

            // Turn to the chosen tree
            lookX += ((chosen - 1) * Spacing - lookX) * min(5 * seconds, 1.0);
            lookY += (middles[chosen] - lookY) * min(5 * seconds, 1.0);
            g.setCameraParams({lookX, EyeHeight, distance}, {lookX, lookY, 0}, {0, 1, 0}, 0.1, 2000);

            ground.draw(g);
            for (ModelCopies& tree : trees) {
                tree.sway = 1;
                tree.draw(g);
            }

            g.text({20, g.height() - 50.0}, 24, format("{:.1f} m away", distance), WHITE);
            g.text({20, g.height() - 22.0}, 16, "W/S or wheel: move    Shift: slowly    Space: move by itself    Left/Right: other tree    T: wind    F10: settings", WHITE);

            settings.draw(); // last, so it's on top of everything
        }
    }
    catch (const exception& e) {
        cerr << "FATAL ERROR: " << e.what() << endl;
        ofstream("error.log") << "FATAL ERROR: " << e.what() << endl;
        return -1;
    }

    return 0;
}
