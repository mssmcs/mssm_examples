// Walk through a forest. Click to look around with the mouse, walk with the arrow keys or WASD, hold
// shift to run, and jump with space. Hold R to rise above the trees, and T for a storm. A game
// controller works too, with both sticks, A to jump, Y to rise and X for a storm.
//
// This shows how to make a place outside look real, and still fast:
//
// - The trees are model files, and their leaves are cut out of a picture. Each kind of tree is a
//   ModelCopies, which draws all of its copies with one call. The library draws those that are far
//   away with fewer leaves.
// - The ground blends pictures of grass, dirt and rock.
// - Haze makes far hills fade into the sky.
// - The wind bends the trees and the grass, and each kind of plant has its own sway.
// - There would be too much grass for the whole forest, so it only grows around the player.
//
// The trunks and the hills are Walls, which stop the player and the sheep. The sheep move, so each
// of them is an Object3d.
//
// The cut-out leaves, the haze, the blended ground and the wind need WebGPU or Vulkan. F10 opens the graphics settings,
// where the player can turn off what makes a computer slow.

#include "game3d.h"
#include "graphics3d.h"
#include "modelshapes.h" // the triangles of spheres and cylinders, to put them together
#include "settingspanel.h"

#include <algorithm>
#include <cmath>
#include <exception>
#include <format>
#include <fstream>
#include <iostream>
#include <map>
#include <numbers>
#include <random>
#include <utility>
#include <vector>

using namespace std;
using namespace mssm;

constexpr double ForestSize = 1000; // from one side to the other
constexpr int    NumTrees = 6000;
constexpr int    NumSheep = 150;
constexpr int    RoundSides = 16;   // of round shapes. They usually have 64, which takes longer to draw.
constexpr double GrassTile = 20;    // grass grows in squares of this size
constexpr double GrassDistance = 60; // from the player
constexpr double Steep = 0.6;       // in radians, about 35 degrees. Steeper ground is rock.
constexpr double Gravity = 25;
constexpr double EyeHeight = 1.7;
constexpr double BirdHeight = 40;
constexpr double Breeze = 4;        // how fast the wind is, in meters per second
constexpr double Storm = 16;

// 0 below from, 1 above to, and a smooth curve between them
double rise(double from, double to, double value)
{
    double part = clamp((value - from) / (to - from), 0.0, 1.0);
    return part * part * (3 - 2 * part);
}

// How high the ground is at a place. Waves of different lengths look like hills.
double groundHeight(double x, double z)
{
    double hills = 9 * sin(x / 60) * cos(z / 75) + 3 * sin(x / 23 + z / 35);
    double mountains = 60 * rise(120, 420, hypot(x, z)) * pow(0.5 + 0.5 * sin(x / 130 + 1) * cos(z / 110), 2);
    double cliffs = 11 * rise(0.5, 0.72, sin(x / 47) * sin(-z / 38)); // flat at the bottom and the top, and steep between
    return hills + mountains + cliffs;
}

// In radians, and 0 is flat
double steepness(double x, double z)
{
    double slopeX = groundHeight(x + 0.5, z) - groundHeight(x - 0.5, z);
    double slopeZ = groundHeight(x, z + 0.5) - groundHeight(x, z - 0.5);
    return atan(hypot(slopeX, slopeZ));
}

// Two paths that wind through the forest and cross where the player starts. 1 is only dirt, and 0 or
// less is none.
double howMuchDirt(double x, double z)
{
    double toFirst = abs(x - 15 * sin(z / 40));
    double toSecond = abs(z - 20 * sin(x / 55));
    return 2 - min(toFirst, toSecond) / 1.5;
}

// Adds a part to a shape, with its center there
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

// A bit of grass is three flat pieces that cross each other, with a picture of blades on each. Their
// normals point up, like the ground's, so they get the same light.
Triangles tuft()
{
    Triangles shape;
    Vec3d     up{0, 0.6, 0};
    for (double angle : {0.0, numbers::pi / 3, 2 * numbers::pi / 3}) {
        Vec3d side{0.5 * cos(angle), 0, 0.5 * sin(angle)};
        auto  first = static_cast<uint32_t>(shape.vertices.size());
        shape.vertices.push_back({-side, {0, 1, 0}, WHITE, Vec2f{0.0f, 1.0f}}); // the last one is the place in the picture
        shape.vertices.push_back({side, {0, 1, 0}, WHITE, Vec2f{1.0f, 1.0f}});
        shape.vertices.push_back({side + up, {0, 1, 0}, WHITE, Vec2f{1.0f, 0.0f}});
        shape.vertices.push_back({-side + up, {0, 1, 0}, WHITE, Vec2f{0.0f, 0.0f}});
        for (uint32_t corner : {0u, 1u, 2u, 0u, 2u, 3u}) {
            shape.indices.push_back(first + corner);
        }
    }
    return shape;
}

// A ball with dents
Triangles stone()
{
    Triangles shape = sphereTriangles(0.4, WHITE, RoundSides);
    for (Vertex3dUV& vertex : shape.vertices) {
        Vec3f p = vertex.pos;
        float size = 1 + 0.25f * sin(9 * p.x + 2) * sin(8 * p.z + 1) + 0.15f * sin(13 * p.y);
        vertex.pos = Vec3f{1.3f * size * p.x, 0.8f * size * p.y, size * p.z};
    }
    return shape;
}

// Squares of grass around the player. When the player walks on, new ones are made in front, and
// those that are too far away disappear. A place always gets the same grass.
class Grass
{
    Model                            model;
    map<pair<int, int>, ModelCopies> tiles;

    static double distanceTo(pair<int, int> tile, Vec3d player)
    {
        return hypot((tile.first + 0.5) * GrassTile - player.x, (tile.second + 0.5) * GrassTile - player.z);
    }

    ModelCopies grow(pair<int, int> tile) const
    {
        mt19937 random(static_cast<unsigned>(tile.first * 1000 + tile.second));
        auto    between = [&](double low, double high) { return uniform_real_distribution(low, high)(random); };

        ModelCopies tufts(model);
        for (int i = 0; i < 1000; i++) {
            double x = (tile.first + between(0, 1)) * GrassTile;
            double z = (tile.second + between(0, 1)) * GrassTile;
            if (howMuchDirt(x, z) < 0.3 && steepness(x, z) < Steep - 0.1) {
                int light = static_cast<int>(between(170, 255));
                tufts.add({x, groundHeight(x, z) - 0.05, z}, Rotation::yawPitchRoll(between(0, numbers::pi), 0), between(0.4, 0.95), Color(light, light, light));
            }
        }
        return tufts;
    }

public:
    explicit Grass(Graphics3d& g)
        : model{Model::fromTriangles(g, tuft(), Material{.picture = Image(g, "grass_blades.png"), .isCutOut = true})} {}

    void update(Vec3d player)
    {
        erase_if(tiles, [&](const auto& tile) { return distanceTo(tile.first, player) > GrassDistance + GrassTile; });
        int reach = static_cast<int>(GrassDistance / GrassTile) + 1;
        int column = static_cast<int>(floor(player.x / GrassTile));
        int row = static_cast<int>(floor(player.z / GrassTile));
        for (int x = column - reach; x <= column + reach; x++) {
            for (int z = row - reach; z <= row + reach; z++) {
                if (!tiles.contains({x, z}) && distanceTo({x, z}, player) < GrassDistance) {
                    tiles.emplace(pair{x, z}, grow({x, z}));
                }
            }
        }
    }

    void draw(Graphics3d& g)
    {
        for (auto& [place, tufts] : tiles) {
            tufts.sway = 5; // grass bends much more easily than a tree
            tufts.draw(g);
        }
    }
};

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
// lighter or darker than the others. Nothing grows on the paths and on steep rock.
ModelCopies scatter(Graphics3d& g, const Model& model, int howMany)
{
    ModelCopies copies(model);
    while (static_cast<int>(copies.size()) < howMany) {
        double x = g.randomDouble(-ForestSize / 2, ForestSize / 2);
        double z = g.randomDouble(-ForestSize / 2, ForestSize / 2);
        if (howMuchDirt(x, z) > -0.5 || steepness(x, z) > Steep - 0.1 || hypot(x, z) < 8) {
            continue;
        }
        int      light = g.randomInt(190, 255);
        Object3d object(model);
        object.turnLeft(g.randomDouble(0, 2 * numbers::pi));
        object.scale = g.randomDouble(0.7, 1.4);
        object.pos = {x, groundHeight(x, z) + object.scale * (model.size().y / 2 - 0.15), z}; // a bit of it is in the ground
        object.tint = Color(light, light, light);
        object.roughness = 0.9; // not shiny
        copies.add(object);     // only its place and look stay in there, not the object
    }
    return copies;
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
        Graphics3d g("Forest", 1200, 800);
        g.setSky(clearSky(g));

        // The sun. Shadows reach far, but those near the player are still sharp.
        g.setLightParams({-1500, 1500, 800}, Color{255, 240, 215});
        g.setShadowDistance(200);
        g.setExposure(1.3);

        // At 170 m, half of what shows is haze. It's thinner higher up, so mountains stand out of it.
        g.setHaze(170, 40);

        // Each picture covers the ones before it. They are 3 m wide, and the ground has 500 squares
        // from one side to the other.
        Ground pictures(Image(g, "grass.jpg"));
        pictures.addWhere(Image(g, "dirt.jpg"), howMuchDirt);
        pictures.addOnSlopes(Image(g, "rock.jpg"), Steep);
        Object3d ground(Model::landscape(g, ForestSize, ForestSize, groundHeight, pictures, 3, 500));
        ground.roughness = 1;

        // Everything is made once, before the loop. Only the grass changes when the player walks.
        ModelCopies oaks = scatter(g, Model::load(g, "oak.glb"), NumTrees / 2);
        ModelCopies ashes = scatter(g, Model::load(g, "ash.glb"), NumTrees / 4);
        ModelCopies pines = scatter(g, Model::load(g, "pine.glb"), NumTrees / 4);
        ModelCopies bushes = scatter(g, Model::load(g, "bush.glb"), 4000);
        ModelCopies stones = scatter(g, Model::fromTriangles(g, stone(), Image(g, "rock.jpg")), 3000);
        Grass       grass(g);

        // How easily the wind bends them. Stones have no sway, so they stay as they are.
        for (ModelCopies* trees : {&oaks, &ashes, &pines}) {
            trees->sway = 1;
        }
        bushes.sway = 1.5;

        // What stops the player and the sheep: the ground, and the trunks but not the crowns. In the
        // braces are the center of a trunk, seen from the middle of the tree, and its size.
        Walls walls;
        walls.addGround(ground);
        for (const ModelCopies* trees : {&oaks, &ashes, &pines}) {
            walls.add(*trees, {{0, -4, 0}, {0.5, 4, 0.5}});
        }
        for (double side : {-1, 1}) { // the edges of the forest
            walls.add({{side * ForestSize / 2, 0, 0}, {40, 400, ForestSize}});
            walls.add({{0, 0, side * ForestSize / 2}, {ForestSize, 400, 40}});
        }

        // They start near the player
        vector<Object3d> flock;
        Model            sheepModel = Model::fromTriangles(g, sheepShape());
        while (flock.size() < NumSheep) {
            double   x = g.randomDouble(-100, 100);
            double   z = g.randomDouble(-100, 100);
            Object3d sheep(sheepModel, {x, groundHeight(x, z) + sheepModel.size().y / 2, z});
            sheep.turnLeft(g.randomDouble(0, 2 * numbers::pi));
            sheep.roughness = 1;
            flock.push_back(sheep);
        }

        Cuboid            player{{0, groundHeight(0, 0) + 0.9, 0}, {0.6, 1.8, 0.6}};
        double            speedUp = 0;
        bool              standing = false;
        double            height = EyeHeight; // of the camera above the feet
        double            wind = Breeze;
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

            // A storm also takes a moment to come and go
            bool wantsStorm = g.isKeyPressed('T') || g.gamepad().isPressed(PadButton::X);
            wind += ((wantsStorm ? Storm : Breeze) - wind) * min(seconds, 1.0);
            g.setWind(Vec3d{0.9, 0, 0.4} * wind);

            camera.lookFrom(player.center + Vec3d{0, height - player.size.y / 2, 0});
            camera.near = 0.1;
            camera.far = 1500;
            g.setCameraParams(camera);

            ground.draw(g);
            for (ModelCopies* copies : {&oaks, &ashes, &pines, &bushes, &stones}) {
                copies->draw(g);
            }
            grass.update(player.center);
            grass.draw(g);
            for (const Object3d& sheep : flock) {
                sheep.draw(g);
            }

            g.text({20, 40}, 24, format("{} trees. Arrow keys: walk. Shift: run. Space: jump. R: rise above the trees. T: storm. F10: settings.", NumTrees));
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
