// Balls of metal and paint under a sunny sky, from polished on the left to dull on the right.
//
// The sky is one picture of everything around the scene. It's twice as wide as it is high, like a
// map of the world. Everything with a roughness or metal reflects it. Free pictures like this are
// called HDRIs, and you can get them from https://polyhaven.com/hdris. To try one, put it in the
// assets folder and change the name below.
//
// Drag with the mouse to turn the camera, and use the wheel to zoom. The left and right arrow keys
// turn the sky, and the space bar removes it.
//
// F10 opens the graphics settings, where the player can turn off what makes a computer slow.

#include "game3d.h"
#include "graphics3d.h"
#include "settingspanel.h"

#include <cmath>
#include <exception>
#include <fstream>
#include <iostream>
#include <vector>

using namespace std;
using namespace mssm;

struct Kind {
    Color  color;
    double metal;
};

int main()
{
    try {
        Graphics3d g("Metal Balls", 1200, 800);
        Image      sky(g, "aarfontein_broken_dam_2k.hdr");
        g.setExposure(1);

        // From the back to the front: silver, gold, copper and blue paint
        const vector<Kind> kinds{{{245, 243, 238}, 1}, {{255, 205, 100}, 1}, {{245, 165, 135}, 1}, {{25, 70, 190}, 0}};
        constexpr int      Columns = 6;

        Model            ball = Model::sphere(g, 1);
        Model            step = Model::box(g, {16.5, 1.4, 2.6}, Color{150, 115, 85});
        vector<Object3d> objects;
        for (int row = 0; row < 4; row++) {
            double height = 1.4 * (3 - row);
            double z = 2.6 * row - 3.9;
            objects.emplace_back(step, Vec3d{0, height - 0.7, z}).roughness = 0.3; // polished wood
            for (int column = 0; column < Columns; column++) {
                Object3d& newBall = objects.emplace_back(ball, Vec3d{2.6 * column - 6.5, height + 1, z});
                newBall.tint = kinds[row].color;
                newBall.metal = kinds[row].metal;
                newBall.roughness = column / (Columns - 1.0); // from 0 to 1
            }
        }

        OrbitCamera camera({0, 4, 0}, 17);
        camera.fov = 0.9; // less than usual, so the balls at the sides stay round
        camera.yaw = 0.25;
        camera.pitch = 0.1;
        double skyTurn = 2.6; // to the left, in radians
        bool   hasSky = true;

        g.setBackground(Color{60, 70, 90}); // for when there is no sky
        g.setShadowDistance(40);
        g.setAmbientOcclusion(1.5); // darker where the balls touch the steps, up to 1.5 away

        SettingsPanel settings(g); // F10 opens it

        while (g.draw()) {
            if (!g.isDrawable()) {
                continue; // skip drawing (minimized?)
            }
            if (g.isKeyPressed(Key::Left)) {
                skyTurn += g.elapsedSeconds();
            }
            if (g.isKeyPressed(Key::Right)) {
                skyTurn -= g.elapsedSeconds();
            }
            if (g.onKeyPress(Key::Space)) {
                hasSky = !hasSky;
            }

            if (hasSky) {
                g.setSky(sky, skyTurn);
            }
            else {
                g.clearSky();
            }

            // The light comes from where the sun is in the picture, 59 degrees high.
            double sunAngle = skyTurn - 0.63;
            g.setLightParams({-95 * sin(sunAngle), 156, -95 * cos(sunAngle)}, Color{255, 240, 215});

            camera.update(g);
            g.setCameraParams(camera);

            for (const Object3d& object : objects) {
                object.draw(g);
            }

            g.text({20, 40}, 24, "Left and right turn the sky. Space removes it. F10 opens the settings.");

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
