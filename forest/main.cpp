// Walk through a forest with 40,000 trees. Click to look around with the mouse, walk with the arrow
// keys or WASD, hold shift to run, and jump with space. Hold R to rise above the trees. A game
// controller works too, with both sticks, A to jump and Y to rise.
//
// This shows how to draw a lot of things that don't move. Each kind of tree, bush and stone is a
// ModelCopies, which draws all of its copies with one call. An Object3d for each would work too, but
// it takes much longer. The sheep do move, so each of them is an Object3d.
//
// The trunks and the hills are Walls, which stop the player and the sheep.
//
// F10 opens the graphics settings, where the player can turn off what makes a computer slow.

#include "game3d.h"
#include "graphics3d.h"
#include "modelshapes.h" // the triangles of cones, spheres and cylinders, to put them together
#include "settingspanel.h"

#include <algorithm>
#include <cmath>
#include <exception>
#include <format>
#include <fstream>
#include <iostream>
#include <numbers>
#include <vector>

using namespace std;
using namespace mssm;

constexpr double ForestSize = 1000; // from one side to the other
constexpr int    NumTrees = 40000;
constexpr int    NumSheep = 150;
constexpr int    RoundSides = 16; // of round shapes. They usually have 64, which takes much longer to draw for so many trees.
constexpr double Gravity = 25;
constexpr double EyeHeight = 1.7;
constexpr double BirdHeight = 40;

// How high the ground is at a place. Waves of different lengths look like hills.
double groundHeight(double x, double z)
{
    return 6 * sin(x / 45) * cos(z / 60) + 2.5 * sin(x / 21 + z / 33);
}

// Model::landscape makes hills in one line. This does it in two steps, because some places are
// greener than others.
Triangles hills()
{
    Triangles ground = landscapeTriangles(ForestSize, ForestSize, groundHeight, WHITE);
    for (Vertex3dUV& vertex : ground.vertices) {
        int dry = static_cast<int>(25 * sin(vertex.pos.x / 13) * sin(vertex.pos.z / 17));
        vertex.color = Color(95 + dry, 120, 60).toRealVec4<Vec4f>();
    }
    return ground;
}

// Adds a part to a shape, with its center there. When a whole tree is a single model, each tree
// is only one copy to draw.
void addPart(Triangles& shape, const Triangles& part, Vec3d center)
{
    auto numBefore = static_cast<uint32_t>(shape.vertices.size());
    for (Vertex3dUV vertex : part.vertices) {
        vertex.pos = Vec3f{Vec3d{vertex.pos} + center};
        shape.vertices.push_back(vertex);
    }
    for (uint32_t index : part.indices) {
        shape.indices.push_back(numBefore + index);
    }
}

Triangles pineTree()
{
    Triangles tree;
    addPart(tree, cylinderTriangles(0.2, 3, Color{95, 70, 50}, RoundSides), {0, 1, 0}); // the middle of the trunk is 1 up, so some of it is in the ground
    addPart(tree, coneTriangles(1.9, 3.2, Color{45, 90, 55}, RoundSides), {0, 3.2, 0});
    addPart(tree, coneTriangles(1.5, 2.8, Color{50, 100, 60}, RoundSides), {0, 4.9, 0});
    addPart(tree, coneTriangles(1, 2.4, Color{55, 110, 65}, RoundSides), {0, 6.6, 0});
    return tree;
}

Triangles leafyTree()
{
    Triangles tree;
    addPart(tree, cylinderTriangles(0.25, 4, Color{110, 85, 60}, RoundSides), {0, 1.5, 0});
    addPart(tree, sphereTriangles(1.9, Color{85, 130, 50}, RoundSides), {0, 4.4, 0});
    addPart(tree, sphereTriangles(1.3, Color{100, 145, 60}, RoundSides), {0, 6, 0});
    return tree;
}

// Its center is in the middle, so an Object3d knows how large it is. It looks toward negative z.
Triangles sheepShape()
{
    Color     wool{235, 230, 215};
    Color     dark{60, 55, 50};
    Triangles body = sphereTriangles(0.45, wool, RoundSides);
    for (Vertex3dUV& vertex : body.vertices) {
        vertex.pos.z *= 1.4f; // longer than it is wide
    }

    Triangles sheep;
    addPart(sheep, body, {0, 0.1, 0.1});
    addPart(sheep, sphereTriangles(0.2, dark, RoundSides), {0, 0.3, -0.6});
    for (double x : {-0.2, 0.2}) {
        for (double z : {-0.2, 0.4}) {
            addPart(sheep, cylinderTriangles(0.06, 0.5, dark, RoundSides), {x, -0.35, z});
        }
    }
    return sheep;
}

// Things that look the same, all over the forest. Each has its own size and direction, and is a bit
// lighter or darker than the others.
ModelCopies scatter(Graphics3d& g, const Model& model, const vector<Vec3d>& places)
{
    ModelCopies copies(model);
    for (Vec3d place : places) {
        int      light = g.randomInt(190, 255);
        Object3d object(model, place);
        object.turnLeft(g.randomDouble(0, 2 * numbers::pi));
        object.scale = g.randomDouble(0.7, 1.4);
        object.tint = Color(light, light, light);
        object.roughness = 0.9; // not shiny
        copies.add(object);     // only its place and look stay in there, not the object
    }
    return copies;
}

// On the ground, which is in walls
vector<Vec3d> randomPlaces(Graphics3d& g, const Walls& walls, int howMany)
{
    vector<Vec3d> places;
    while (static_cast<int>(places.size()) < howMany) {
        double x = g.randomDouble(-ForestSize / 2, ForestSize / 2);
        double z = g.randomDouble(-ForestSize / 2, ForestSize / 2);
        if (hypot(x, z) > 8) { // leave some space where the player starts
            places.push_back({x, walls.groundBelow({x, 100, z}).value(), z});
        }
    }
    return places;
}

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
        double up = 1 - 2.0 * y / height; // 1 is straight up, and 0 is the horizon
        Color  color = up > 0 ? between(Color{195, 220, 235}, Color{70, 130, 200}, sqrt(up)) : Color{75, 105, 60}; // like the forest, for what is behind its edge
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
        Graphics3d g("Forest", 1200, 800);
        g.setSky(clearSky(g));

        // The sun. Shadows reach far, but those near the player are still sharp.
        g.setLightParams({-1500, 1500, 800}, Color{255, 240, 215});
        g.setShadowDistance(200);
        g.setExposure(1.3);

        Object3d ground(Model::fromTriangles(g, hills()));
        ground.roughness = 1;

        // What stops the player and the sheep. The first of them is the ground, because everything
        // else is put on it.
        Walls walls;
        walls.addGround(ground);

        // Everything is made once, before the loop
        vector<Vec3d> pines = randomPlaces(g, walls, NumTrees * 2 / 3);
        vector<Vec3d> leafyTrees = randomPlaces(g, walls, NumTrees - NumTrees * 2 / 3);
        vector<ModelCopies> forest;
        forest.push_back(scatter(g, Model::fromTriangles(g, pineTree()), pines));
        forest.push_back(scatter(g, Model::fromTriangles(g, leafyTree()), leafyTrees));
        forest.push_back(scatter(g, Model::fromTriangles(g, sphereTriangles(0.6, Color{75, 115, 50}, RoundSides)), randomPlaces(g, walls, 8000))); // bushes
        forest.push_back(scatter(g, Model::fromTriangles(g, sphereTriangles(0.35, Color{130, 130, 125}, RoundSides)), randomPlaces(g, walls, 8000))); // stones

        // The trunks, but not the crowns. In the braces are the center of a trunk in the model, and
        // its size.
        walls.add(forest[0], {{0, 1, 0}, {0.4, 3, 0.4}});
        walls.add(forest[1], {{0, 1.5, 0}, {0.5, 4, 0.5}});
        for (double side : {-1, 1}) { // the edges of the forest
            walls.add({{side * ForestSize / 2, 0, 0}, {40, 100, ForestSize}});
            walls.add({{0, 0, side * ForestSize / 2}, {ForestSize, 100, 40}});
        }

        // They start near the player
        vector<Object3d> flock;
        Model            sheepModel = Model::fromTriangles(g, sheepShape());
        while (flock.size() < NumSheep) {
            double   x = g.randomDouble(-100, 100);
            double   z = g.randomDouble(-100, 100);
            Object3d sheep(sheepModel, {x, walls.groundBelow({x, 100, z}).value() + sheepModel.size().y / 2, z});
            sheep.turnLeft(g.randomDouble(0, 2 * numbers::pi));
            sheep.roughness = 1;
            flock.push_back(sheep);
        }

        Cuboid            player{{0, walls.groundBelow({0, 100, 0}).value() + 0.9, 0}, {0.6, 1.8, 0.6}};
        double            speedUp = 0;
        bool              standing = false;
        double            height = EyeHeight; // of the camera above the feet
        FirstPersonCamera camera;
        SettingsPanel     settings(g); // F10 opens it

        while (g.draw()) {
            if (!g.isDrawable()) {
                continue; // skip drawing (minimized?)
            }
            double seconds = min(g.elapsedSeconds(), 0.1);

            if (g.onMousePress(MouseButton::Left)) {
                g.captureMouse(true);
            }
            if (g.onKeyPress(Key::ESC)) {
                g.captureMouse(false);
            }

            // Look, walk and jump
            camera.update(g);
            Vec3d velocity = walkDirection(g, camera) * (g.isKeyPressed(Key::LeftShift) ? 20 : 5);
            speedUp -= Gravity * seconds;
            if (standing && (g.onKeyPress(Key::Space) || g.gamepad().onPress(PadButton::A))) {
                speedUp = 8;
            }
            velocity.y = speedUp;
            standing = move(player, velocity * seconds, walls).bottom;
            if (standing) {
                speedUp = 0;
            }

            // Sheep walk forward. Those that something stops turn until they can go on.
            for (Object3d& sheep : flock) {
                Vec3d walk = sheep.forward() * 0.8;
                sheep.velocity = {walk.x, sheep.velocity.y - Gravity * seconds, walk.z};
                Sides3d stopped = sheep.update(seconds, walls);
                if (stopped.left || stopped.right || stopped.front || stopped.back) {
                    sheep.turnLeft(1.5 * seconds);
                }
            }

            // Rise quickly at first and then slower, and the same on the way down
            bool wantsToRise = g.isKeyPressed('R') || g.gamepad().isPressed(PadButton::Y);
            height += ((wantsToRise ? BirdHeight : EyeHeight) - height) * min(2 * seconds, 1.0);

            camera.lookFrom(player.center + Vec3d{0, height - player.size.y / 2, 0});
            camera.near = 0.1;
            camera.far = 1500;
            g.setCameraParams(camera);

            ground.draw(g);
            for (ModelCopies& copies : forest) {
                copies.draw(g);
            }
            for (const Object3d& sheep : flock) {
                sheep.draw(g);
            }

            g.text({20, 40}, 24, format("{} trees. Arrow keys: walk. Shift: run. Space: jump. R: rise above the trees. F10: settings.", NumTrees));
            if (!g.isMouseCaptured()) {
                g.text({g.width() / 2.0, 200}, 30, "Click to look around with the mouse", WHITE, HAlign::center);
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
