// Glass balls and windows between solid posts, to show how to draw see-through models.
//
// A color's alpha says how solid it is, from 0 (invisible) to 255 (solid). The order matters:
//   1. Draw everything solid first, in any order.
//   2. Then draw the see-through models, from the farthest to the nearest.
// Otherwise a see-through model hides whatever is drawn behind it later. Hold S to see that.
//
// Drag with the mouse to turn the camera, and use the wheel to zoom. The space bar stops time.
//
// There are two programs with this same code, one for WebGPU and one for Vulkan. The folders
// next to this file only choose which.
//
// F10 opens the graphics settings, where the player can turn off what makes a computer slow.

#include "game3d.h"
#include "graphics3d.h"
#include "settingspanel.h"

#include <algorithm>
#include <cmath>
#include <exception>
#include <fstream>
#include <iostream>
#include <vector>

using namespace std;
using namespace mssm;

constexpr int    Rows = 13; // and as many columns
constexpr double Spacing = 2.5;

// The glass that is farther from the camera comes first
void sortByDistance(vector<Object3d>& glass, Vec3d camera)
{
    sort(glass.begin(), glass.end(), [&](const Object3d& a, const Object3d& b) {
        return (a.pos - camera).magnitude() > (b.pos - camera).magnitude();
    });
}

void drawAll(Graphics3d& g, const vector<Object3d>& objects)
{
    for (const Object3d& object : objects) {
        object.draw(g);
    }
}

int main()
{
    try {
        Graphics3d g("Glass Garden", 1200, 800);
        g.setBackground(Color{150, 190, 225});

        // Many objects share each of these
        Model post = Model::cylinder(g, 0.25, 2, Color{120, 85, 60});
        Model knob = Model::sphere(g, 0.4, Color{235, 190, 60});
        Model ball = Model::sphere(g, 0.8);
        Model window = Model::box(g, {2, 2.4, 0.1});

        const vector<Color> tints{{255, 90, 90, 100}, {90, 220, 120, 100}, {90, 140, 255, 100}, {255, 255, 255, 60}};

        vector<Object3d> solids;
        solids.emplace_back(Model::floor(g, Rows * Spacing + 4, Rows * Spacing + 4, Color{95, 135, 85}));
        vector<Object3d> glass;
        for (int row = 0; row < Rows; row++) {
            for (int column = 0; column < Rows; column++) {
                Vec3d place{(column - Rows / 2) * Spacing, 0, (row - Rows / 2) * Spacing};
                if ((row + column) % 2 == 0) {
                    solids.emplace_back(post, place + Vec3d{0, 1, 0});
                    solids.emplace_back(knob, place + Vec3d{0, 2.3, 0});
                }
                else {
                    // Every third row has windows
                    bool isWindow = row % 3 == 1;
                    glass.emplace_back(isWindow ? window : ball, place + Vec3d{0, 1.5, 0});
                    glass.back().tint = tints[(row + 2 * column) % tints.size()];
                }
            }
        }

        OrbitCamera camera({0, 1, 0}, 22);
        double      time = 0;
        bool        isPaused = false;

        SettingsPanel settings(g); // F10 opens it

        while (g.draw()) {
            if (!g.isDrawable()) {
                continue; // skip drawing (minimized?)
            }
            if (g.onKeyPress(Key::Space)) {
                isPaused = !isPaused;
            }
            if (!isPaused) {
                time += g.elapsedSeconds();
            }

            camera.update(g);
            g.setCameraParams(camera);
            g.setLightParams({20, 40, 30}, WHITE);

            // The glass floats up and down, in waves
            for (Object3d& piece : glass) {
                piece.pos.y = 1.5 + 0.25 * sin(2 * time + 0.5 * piece.pos.x + 0.3 * piece.pos.z);
            }

            sortByDistance(glass, camera.camera);
            if (g.isKeyPressed('S')) {
                reverse(glass.begin(), glass.end()); // now the nearest comes first
                drawAll(g, glass);
                drawAll(g, solids);
                g.text({20, 40}, 24, "Wrong order: the glass hides what is behind it");
            }
            else {
                drawAll(g, solids);
                drawAll(g, glass);
                g.text({20, 40}, 24, "Solid models first, then the glass. Hold S for the wrong order.");
            }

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
