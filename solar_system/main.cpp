// The solar system, made with the 3D game kit. The sizes, distances and speeds aren't to scale.
//
// Drag with the mouse to turn the camera, and use the wheel to zoom. The keys 0 to 8 choose
// what to look at, and the space bar stops time.
//
// F10 opens the graphics settings, where the player can turn off what makes a computer slow.

#include "game3d.h"
#include "graphics3d.h"
#include "settingspanel.h"

#include <cmath>
#include <exception>
#include <fstream>
#include <iostream>
#include <numbers>
#include <string>
#include <vector>

using namespace std;
using namespace mssm;

// Goes around something else in a circle
struct Planet {
    string   name;
    Object3d body;
    double   distance;  // from the sun
    double   orbitTime; // seconds for one trip around the sun
    double   dayTime;   // seconds to turn around once
    double   angle{0};  // where it is on its orbit

    void update(double seconds, Vec3d center)
    {
        angle += 2 * numbers::pi / orbitTime * seconds;
        body.pos = center + distance * Vec3d{cos(angle), 0, -sin(angle)};
        body.turnLeft(2 * numbers::pi / dayTime * seconds);
    }
};

void drawOrbit(Graphics3d& g, double radius, Color color)
{
    const int sides = 120;
    Vec3d last{radius, 0, 0};
    for (int i = 1; i <= sides; i++) {
        double angle = 2 * numbers::pi * i / sides;
        Vec3d next{radius * cos(angle), 0, radius * sin(angle)};
        g.line3d(last, next, color);
        last = next;
    }
}

int main()
{
    try {
        Graphics3d g("Solar System", 1280, 800);

        Object3d sun(Model::sphere(g, 3, Color(255, 210, 90)));
        sun.glows = true;                   // it has its own light,
        g.setLightParams({0, 0, 0}, WHITE); // and the light for everything else comes from its center
        g.setShadowDistance(100);           // the planets and moons shade each other

        vector<Planet> planets{
            {"Mercury", Object3d(Model::sphere(g, 0.35, Color(170, 160, 150))), 5, 8, 20},
            {"Venus", Object3d(Model::sphere(g, 0.7, Color(235, 200, 140))), 7.5, 14, 30},
            {"Earth", Object3d(Model::sphere(g, 0.8, Image(g, "earth.png"))), 11, 24, 5},
            {"Mars", Object3d(Model::sphere(g, 0.5, Color(210, 100, 60))), 14.5, 40, 5},
            {"Jupiter", Object3d(Model::sphere(g, 1.8, Image(g, "jupiter.png"))), 20, 70, 3},
            {"Saturn", Object3d(Model::sphere(g, 1.5, Color(225, 200, 150))), 27, 110, 3},
            {"Uranus", Object3d(Model::sphere(g, 1, Color(160, 220, 230))), 33, 160, 4},
            {"Neptune", Object3d(Model::sphere(g, 1, Color(80, 120, 230))), 38, 220, 4},
        };
        for (auto& planet : planets) {
            planet.angle = g.randomDouble(0, 2 * numbers::pi);
        }
        const Planet& earth = planets[2];
        const Planet& saturn = planets[5];

        Planet   moon{"Moon", Object3d(Model::sphere(g, 0.2, Color(200, 200, 200))), 1.6, 4, 4};
        Object3d ring(Model::cylinder(g, 3, 0.03, Color(130, 112, 80)));
        ring.tipUp(0.4);
        ring.glows = true; // the sun is too low over it to light it well,
        ring.glowAmount = 0; // but it isn't a lamp, so it has no halo

        // All of the stars share one model
        Model            starModel = Model::box(g, {1, 1, 1});
        vector<Object3d> stars;
        for (int i = 0; i < 600; i++) {
            Vec3d direction{g.randomDouble(-1, 1), g.randomDouble(-1, 1), g.randomDouble(-1, 1)};
            if (direction.magnitude() > 0.1) {
                stars.emplace_back(starModel, direction.unit() * 500);
                stars.back().scale = g.randomDouble(0.5, 1.5);
                stars.back().glows = true;
            }
        }

        OrbitCamera camera({0, 0, 0}, 45);
        int         lookAt = 0; // 0 is the sun, and 1 is the first planet
        bool        isPaused = false;

        SettingsPanel settings(g); // F10 opens it

        while (g.draw()) {
            double seconds = isPaused ? 0 : g.elapsedSeconds();

            if (g.onKeyPress(Key::Space)) {
                isPaused = !isPaused;
            }
            for (int i = 0; i <= 8; i++) {
                if (g.onKeyPress(static_cast<char>('0' + i))) {
                    lookAt = i;
                    camera.distance = i == 0 ? 45 : 5 * planets[i - 1].body.size().x;
                }
            }

            for (auto& planet : planets) {
                planet.update(seconds, sun.pos);
            }
            moon.update(seconds, earth.body.pos);
            ring.pos = saturn.body.pos;

            camera.target = lookAt == 0 ? sun.pos : planets[lookAt - 1].body.pos;
            camera.update(g);
            g.setCameraParams(camera);

            for (auto& star : stars) {
                star.draw(g);
            }
            sun.draw(g);
            for (auto& planet : planets) {
                drawOrbit(g, planet.distance, Color(80, 80, 110));
                planet.body.draw(g);
            }
            moon.body.draw(g);
            ring.draw(g);

            g.text({20, 40}, 28, lookAt == 0 ? "Sun" : planets[lookAt - 1].name);
            g.text({20, g.height() - 20.0}, 18, "Drag: turn    Wheel: zoom    0 to 8: look at the sun or a planet    Space: stop time    F10: settings", GREY);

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
