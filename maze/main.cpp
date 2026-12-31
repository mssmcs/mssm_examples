// Light all of the lamps to open the gate, and then find the way out. Click to start. Look
// around with the mouse, walk with WASD or the arrow keys, and click on a lamp to light it.
// Esc gives the mouse pointer back.
// A game controller works too: walk and look with the sticks, and light a lamp with A.
//
// This shows the 3D game kit: a first-person camera, a captured mouse, and a ray that tells
// what the player looks at.
//
// F10 opens the graphics settings, where the player can turn off what makes a computer slow.

#include "game3d.h"
#include "graphics3d.h"
#include "settingspanel.h"

#include <algorithm>
#include <exception>
#include <format>
#include <fstream>
#include <iostream>
#include <numbers>
#include <optional>
#include <string>
#include <vector>

using namespace std;
using namespace mssm;

// # is a wall, L a lamp, S the start and G the gate. Try your own maze!
const vector<string> Level{
    "#################",
    "#S#.......#.....#",
    "#.#.#####.###.#.G",
    "#.#.....#.....#.#",
    "#.###.#.#######.#",
    "#...#.......#...#",
    "###.#.#####.#.###",
    "#L#.#.......#.#L#",
    "#.#.#.#.#####.#.#",
    "#...#.#.....#...#",
    "#.###.#####.###.#",
    "#.#L..........#.#",
    "#.###.#.#####.#.#",
    "#.......#L......#",
    "#################",
};

constexpr double CellSize = 3; // how wide, deep and high each wall is
constexpr double Reach = 4;    // how far away a lamp can be lit

struct Lamp {
    Object3d post;
    Object3d bulb;
    bool     isLit{false};
};

// Everything in the maze, and the rules of the game
struct Maze {
    vector<Object3d> walls;
    vector<Lamp>     lamps;
    vector<Object3d> gate; // empty when it's open
    Vec3d            start;

    explicit Maze(Graphics3d& g)
    {
        Model brick = Model::box(g, {CellSize, CellSize, CellSize}, Image(g, "brick.png"));
        Model door = Model::box(g, {CellSize, CellSize, CellSize}, Color{110, 70, 35});
        Model post = Model::cylinder(g, 0.1, 1.2, Color{60, 60, 70});
        Model bulb = Model::sphere(g, 0.25, WHITE);

        for (size_t row = 0; row < Level.size(); row++) {
            for (size_t column = 0; column < Level[row].size(); column++) {
                Vec3d cell{column * CellSize, 0, row * CellSize}; // the middle of its floor
                Vec3d middle = cell + Vec3d{0, CellSize / 2, 0};
                switch (Level[row][column]) {
                case '#': walls.emplace_back(brick, middle); break;
                case 'G': gate.emplace_back(door, middle); break;
                case 'L': lamps.push_back({Object3d(post, cell + Vec3d{0, 0.6, 0}), Object3d(bulb, cell + Vec3d{0, 1.4, 0})}); break;
                case 'S': start = cell; break;
                }
            }
        }
    }

    // What stops the player, and what the player can't look through
    vector<Cuboid> solids() const
    {
        vector<Cuboid> boxes;
        for (const Object3d& wall : walls) {
            boxes.push_back(wall.box());
        }
        for (const Object3d& door : gate) {
            boxes.push_back(door.box());
        }
        return boxes;
    }

    // The lamp that a ray hits, if it's close enough and there's no wall in front of it
    Lamp* lampAt(const Ray& ray)
    {
        double toWall = hitDistance(ray, solids()).value_or(Reach);
        for (Lamp& lamp : lamps) {
            optional<double> distance = hitDistance(ray, lamp.bulb.sphere());
            if (distance && *distance < min(toWall, Reach)) {
                return &lamp;
            }
        }
        return nullptr;
    }

    void light(Lamp& lamp)
    {
        lamp.isLit = true;
        lamp.bulb.tint = Color{255, 220, 100};
        lamp.bulb.glows = true;
        if (lampsLeft() == 0) {
            gate.clear();
        }
    }

    int lampsLeft() const { return count_if(lamps.begin(), lamps.end(), [](const Lamp& lamp) { return !lamp.isLit; }); }

    // Outside of the walls?
    bool isOutside(Vec3d pos) const
    {
        double width = Level[0].size() * CellSize;
        double depth = Level.size() * CellSize;
        // The first cell's middle is at 0, so its outer side is half a cell before that
        Vec3d fromCorner = pos + Vec3d{CellSize / 2, 0, CellSize / 2};
        return fromCorner.x < 0 || fromCorner.x > width || fromCorner.z < 0 || fromCorner.z > depth;
    }

    void draw(Graphics3d& g) const
    {
        for (const Object3d& wall : walls) {
            wall.draw(g);
        }
        for (const Object3d& door : gate) {
            door.draw(g);
        }
        for (const Lamp& lamp : lamps) {
            lamp.post.draw(g);
            lamp.bulb.draw(g);
        }
    }
};

int main()
{
    try {
        Graphics3d g("Maze", 1200, 800);
        g.setBackground(Color{25, 30, 55});

        Maze     maze(g);
        Object3d ground(Model::floor(g, 200, 200, Image(g, "stone.png"), CellSize));

        // Nobody sees the player, so a box will do. It's what the walls stop.
        Object3d player(Model::box(g, {0.8, 1.7, 0.8}), maze.start + Vec3d{0, 0.85, 0});

        FirstPersonCamera camera;
        camera.yaw = numbers::pi; // the way out of the start is toward positive z

        SettingsPanel settings(g); // F10 opens it

        while (g.draw()) {
            if (!g.isDrawable()) {
                continue; // skip drawing (minimized?)
            }
            double seconds = min(g.elapsedSeconds(), 0.1);
            bool   hasWon = maze.isOutside(player.pos);

            // The first click captures the mouse, and the next ones are for the game
            bool isClick = g.onMousePress(MouseButton::Left);
            bool isAction = (isClick && g.isMouseCaptured()) || g.gamepad().onPress(PadButton::A);
            if (isClick) {
                g.captureMouse(true);
            }
            if (g.onKeyPress(Key::ESC)) {
                g.captureMouse(false);
            }

            // Look and walk
            camera.update(g);
            player.velocity = 4 * walkDirection(g, camera);
            player.update(seconds, maze.solids());
            camera.lookFrom(player.pos + Vec3d{0, 0.75, 0});

            // Light the lamp in the middle of the window
            Vec2d middle{g.width() / 2.0, g.height() / 2.0};
            Lamp* lamp = maze.lampAt(rayThrough(g, camera, middle));
            if (lamp && lamp->isLit) {
                lamp = nullptr;
            }
            if (lamp && isAction) {
                maze.light(*lamp);
                lamp = nullptr;
            }

            // The light is a torch above the player's head
            g.setLightParams(camera.camera + Vec3d{0, 0.4, 0}, Color{255, 235, 205});
            g.setCameraParams(camera);
            ground.draw(g);
            maze.draw(g);

            // 2D shapes and text go on top
            g.ellipse(middle, 8, 8, WHITE, lamp ? YELLOW : TRANSPARENT);
            if (lamp) {
                if (auto label = toScreen(g, camera, lamp->bulb.pos + Vec3d{0, 0.4, 0})) {
                    g.text(*label, 24, "Click to light", YELLOW, HAlign::center);
                }
            }
            g.text({20, 40}, 30, maze.gate.empty() ? "The gate is open!" : format("Lamps to light: {}", maze.lampsLeft()));
            if (hasWon) {
                g.text({middle.x, 200}, 50, "You found the way out!", YELLOW, HAlign::center);
            }
            else if (!g.isMouseCaptured()) {
                g.text({middle.x, 200}, 30, "Click to look around with the mouse", WHITE, HAlign::center);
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
