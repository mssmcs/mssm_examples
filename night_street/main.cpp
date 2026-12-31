// Drive through a town at night. Turn with left and right, and drive with up and down. L turns
// the headlights on and off. A game controller works too, with the left stick and the X button.
//
// This shows several lights in one scene: the moon, a light for each street lamp, and cones of
// light for the headlights. The road is wet and the car is polished, so they reflect the lights in
// different ways. All of the shapes and pictures are made in the program.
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
#include <numbers>
#include <vector>

using namespace std;
using namespace mssm;

constexpr Color LampColor{255, 200, 120};

// Something that glows shows its full color, even in the dark, with a halo around it. It doesn't light
// up other things.
Object3d glowing(const Model& model, Vec3d pos)
{
    Object3d object(model, pos);
    object.glows = true;
    return object;
}

// The parts of the car stay at the same place on it when it moves and turns
void drawPart(Graphics3d& g, Object3d& part, const Object3d& car, Vec3d placeOnCar, double lean = 0)
{
    part.pos = car.pos + car.rotation * placeOnCar;
    part.rotation = car.rotation;
    part.rollRight(lean);
    part.draw(g);
}

// Rough asphalt with smooth puddles in it. This makes the pictures one pixel at a time. For something
// like bricks, you'd load pictures from files instead.
Material wetRoad(Graphics3d& g)
{
    constexpr int size = 256;
    Image bumps(g, size, size, WHITE, true); // true, because the pixels change
    Image roughness(g, size, size, WHITE, true);

    struct Puddle {
        Vec2d  center;
        double radius;
    };
    vector<Puddle> puddles;
    for (int i = 0; i < 14; i++) {
        puddles.push_back({{g.randomDouble(0, size), g.randomDouble(0, size)}, g.randomDouble(8, 30)});
    }

    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            // How deep the water is, from 0 at the edge of a puddle to 1. The picture repeats, so a
            // puddle at one side goes on at the other side.
            double water = 0;
            for (const Puddle& puddle : puddles) {
                double across = remainder(x - puddle.center.x, size);
                double down = remainder(y - puddle.center.y, size);
                water = max(water, min(1.0, (puddle.radius - hypot(across, down)) / 6));
            }

            // Red says how much a pixel leans to the right, and green to the top. 128 is not at all.
            double lean = 40 * (1 - water);
            bumps.setPixel(x, y, Color(static_cast<int>(128 + g.randomDouble(-lean, lean)), static_cast<int>(128 + g.randomDouble(-lean, lean)), 245));

            // White is dull, and black is a mirror
            int gray = static_cast<int>(180 - 150 * water);
            roughness.setPixel(x, y, Color(gray, gray, gray));
        }
    }
    bumps.updatePixels();
    roughness.updatePixels();
    return {.color = Color{105, 105, 115}, .bumps = bumps, .roughness = roughness};
}

int main()
{
    try {
        Graphics3d g("Night Street", 1200, 800);
        g.setBackground(Color{8, 10, 25});

        // The main light is the moon. It's weak and blue, and the only light that makes shadows.
        g.setLightParams({-60, 100, 50}, Color{40, 45, 75});
        g.setShadowDistance(60);

        // Let in more light than normal, because it's dark. Where the headlights shine on a wall, it still
        // keeps its color, instead of turning white.
        g.setExposure(1.5);

        vector<Object3d> scenery; // everything that doesn't move
        vector<Object3d> lamps;   // the parts that glow
        vector<Cuboid>   walls;   // what stops the car

        // All of it is road, except for the blocks. Each copy of the pictures is 12 wide.
        scenery.emplace_back(Model::floor(g, 90, 90, wetRoad(g), 12));

        // Nine blocks with a house on each, and roads that are 8 wide between them
        Model block = Model::box(g, {14, 0.2, 14}, Color{120, 140, 110});
        Model window = Model::box(g, {1.2, 1.4, 0.1}, Color{255, 220, 140});
        Model sideWindow = window.turned(numbers::pi / 2);
        Model pole = Model::cylinder(g, 0.1, 5, Color{90, 90, 100});
        Model bulb = Model::sphere(g, 0.3, LampColor);

        for (int x : {-22, 0, 22}) {
            for (int z : {-22, 0, 22}) {
                scenery.emplace_back(block, Vec3d(x, 0.1, z));

                double height = g.randomInt(2, 4) * 3;
                Object3d house(Model::box(g, {9, height, 9}, Color{170, 150, 140}), Vec3d(x, height / 2, z));
                scenery.push_back(house);
                walls.push_back(house.box());

                // Some of the windows are lit
                for (double y = 2; y < height; y += 3) {
                    for (int across : {-3, 0, 3}) {
                        for (double side : {-4.5, 4.5}) {
                            if (g.randomTrue(0.3)) {
                                scenery.push_back(glowing(window, Vec3d(x + across, y, z + side)));
                            }
                            if (g.randomTrue(0.3)) {
                                scenery.push_back(glowing(sideWindow, Vec3d(x + side, y, z + across)));
                            }
                        }
                    }
                }

                // A lamp at two of the block's corners
                for (double corner : {-6.5, 6.5}) {
                    scenery.emplace_back(pole, Vec3d(x + corner, 2.5, z + corner));
                    lamps.push_back(glowing(bulb, Vec3d(x + corner, 5.2, z + corner)));
                }
            }
        }

        // These stop the car at the edge of the town. They aren't drawn.
        walls.push_back({{0, 0, -44}, {90, 10, 2}});
        walls.push_back({{0, 0, 44}, {90, 10, 2}});
        walls.push_back({{-44, 0, 0}, {2, 10, 90}});
        walls.push_back({{44, 0, 0}, {2, 10, 90}});

        Object3d car(Model::box(g, {1.9, 0.7, 4}, Color{210, 40, 40}), {11, 0.8, 34});
        Object3d cabin(Model::box(g, {1.6, 0.6, 2}, Color{150, 160, 180}));
        Object3d wheel(Model::cylinder(g, 0.4, 0.3, Color{50, 50, 50}));
        Object3d frontLight = glowing(Model::box(g, {0.4, 0.25, 0.1}, WHITE), {});
        Object3d backLight = glowing(Model::box(g, {0.4, 0.2, 0.1}, RED), {});
        frontLight.glowAmount = 3; // brighter than the windows and lamps
        car.roughness = 0.25; // polished paint
        cabin.roughness = 0.05; // glass
        wheel.roughness = 0.9; // rubber
        car.hitScale = 0.7; // its box doesn't turn with it, so this lets it get closer to a house

        double speed = 0;
        bool   headlightsOn = true;

        FollowCamera camera;
        camera.distance = 9;
        camera.height = 3;

        SettingsPanel settings(g); // F10 opens it

        while (g.draw()) {
            if (!g.isDrawable()) {
                continue; // skip drawing (minimized?)
            }
            double seconds = min(g.elapsedSeconds(), 0.1);

            // The car only turns while it moves
            Vec2d move = moveDirection(g);
            bool  braking = move.y > 0; // down, which also drives backward
            speed += (-14 * move.y - speed) * min(1.5 * seconds, 1.0); // up is negative on the screen
            car.turnLeft(-0.15 * move.x * speed * seconds);
            car.velocity = car.forward() * speed;
            car.update(seconds, walls);

            if (g.onKeyPress('L') || g.gamepad().onPress(PadButton::X)) {
                headlightsOn = !headlightsOn;
            }

            camera.follow(car, seconds);
            g.setCameraParams(camera);

            // Lights are only for one frame, so add them again in each one
            for (const Object3d& lamp : lamps) {
                g.addLight(lamp.pos, LampColor, 14); // shines up to 14 away
            }
            for (double side : {-0.65, 0.65}) {
                Vec3d front = car.pos + car.rotation * Vec3d{side, 0.3, -2.1};
                Vec3d back = car.pos + car.rotation * Vec3d{side, 0.1, 2.5};
                if (headlightsOn) {
                    Vec3d direction = car.forward() - Vec3d{0, 0.15, 0}; // down a little, onto the road
                    g.addSpotLight(front, direction, 0.35, WHITE, 25);
                }
                if (braking) {
                    g.addLight(back, Color{150, 0, 0}, 5);
                }
            }

            for (const Object3d& thing : scenery) {
                thing.draw(g);
            }
            for (const Object3d& lamp : lamps) {
                lamp.draw(g);
            }

            car.draw(g);
            drawPart(g, cabin, car, {0, 0.65, 0.3});
            for (double side : {-1.0, 1.0}) {
                drawPart(g, wheel, car, {side, -0.35, -1.2}, numbers::pi / 2); // a cylinder stands upright at first
                drawPart(g, wheel, car, {side, -0.35, 1.2}, numbers::pi / 2);
            }
            for (double side : {-0.65, 0.65}) {
                if (headlightsOn) {
                    drawPart(g, frontLight, car, {side, 0, -2});
                }
                drawPart(g, backLight, car, {side, 0.1, 2});
            }

            g.text({20, 40}, 24, "Drive with the arrow keys. L turns the headlights on and off. F10 opens the settings.");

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
