// Barrels roll down a hill into a wall of crates. Press B for another barrel, click something to
// push it, and press R to build the wall again. Drag with the mouse to look around, and use the wheel
// to zoom.
//
// Press V to walk there yourself, with the arrow keys or WASD, the mouse and space. You can climb the
// hill and push the crates. But watch out for the barrels, because they're heavier than you.
//
// This shows how to use physics3d. A World3d works out where everything goes. Each thing has a body
// in that world and an Object3d to draw, and place moves the object to where its body went. The player
// is a Player3d instead, which stays upright and climbs hills.

#include "graphics3d.h"
#include "modelshapes.h" // the triangles of cylinders and rings, to put a barrel together
#include "physics3d.h"

#include <algorithm>
#include <cmath>
#include <exception>
#include <format>
#include <iostream>
#include <numbers>
#include <vector>

using namespace std;
using namespace mssm;

constexpr double LandSize = 160;     // from one side to the other
constexpr double HillHeight = 18;
constexpr double TopOfHill = -55;    // z of the place where the barrels start
constexpr size_t MostBarrels = 60;   // after that, the oldest one disappears
constexpr double BarrelSeconds = 2;  // from one barrel to the next

// How high the ground is at a place. It's flat in front, and there's a hill in the back.
double groundHeight(double x, double z)
{
    double part = clamp((-10 - z) / 50, 0.0, 1.0);           // from 0 at the bottom of the hill to 1 at the top
    double hill = HillHeight * part * part * (3 - 2 * part); // steep only in the middle
    double valley = 0.01 * x * x * part;                     // the sides are higher, so barrels stay in the middle
    return hill + valley;
}

// Something that the physics moves
struct Thing {
    Object3d object;
    Body3d   body;
};

void draw(Graphics3d& g, vector<Thing>& things)
{
    for (Thing& thing : things) {
        thing.body.place(thing.object); // moves and turns it to where its body is
        thing.object.draw(g);
    }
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

// Wood with three rings of iron, 1.2 m high
Triangles barrelShape()
{
    Triangles barrel = cylinderTriangles(0.45, 1.2, Color{165, 100, 50}, 32);
    for (double y : {-0.4, 0.0, 0.4}) {
        addPart(barrel, torusTriangles(0.45, 0.06, Color{70, 70, 80}, 32), {0, y, 0});
    }
    return barrel;
}

// It lies on its side at the top of the hill, so it starts to roll
Thing makeBarrel(Graphics3d& g, World3d& world, const Model& model)
{
    double   x = g.randomDouble(-4, 4);
    Object3d barrel(model, {x, groundHeight(x, TopOfHill) + 1.5, TopOfHill});
    barrel.scale = 1.5;
    barrel.rotation = Rotation::yawPitchRoll(g.randomDouble(-0.2, 0.2), 0, numbers::pi / 2);

    Body3d body = world.addCylinder(barrel, 200); // 200 kg
    body.setVelocity({0, 0, 3});
    return {barrel, body};
}

vector<Thing> makeCrates(Graphics3d& g, World3d& world, const Model& model)
{
    vector<Thing> crates;
    for (int row = 0; row < 6; row++) {
        for (int column = 0; column < 10 - row; column++) {
            double   x = column - (9 - row) / 2.0; // each one stands on two others
            Object3d crate(model, {x * 1.02, 0.5 + row, 0});
            int      light = g.randomInt(190, 255);
            crate.tint = Color(light, light, light);
            crates.push_back({crate, world.addBox(crate, 10)});
        }
    }
    return crates;
}

// 1.8 m high
Triangles personShape()
{
    Triangles person = cylinderTriangles(0.3, 1.4, Color{60, 90, 190}, 24);
    addPart(person, sphereTriangles(0.2, Color{235, 190, 150}, 24), {0, 0.9, 0});
    return person;
}

int main()
{
    try {
        Graphics3d g("Barrel hill", 1200, 800);
        g.setBackground(Color{165, 200, 230});
        g.setLightParams({50, 80, 90}, Color{255, 245, 225});
        g.setShadowDistance(120);

        Object3d ground(Model::landscape(g, LandSize, LandSize, groundHeight, Color{100, 140, 65}));
        ground.roughness = 1;
        Model crateModel = Model::box(g, {1, 1, 1}, Color{215, 160, 95});
        Model barrelModel = Model::fromTriangles(g, barrelShape());

        World3d world; // everything in it falls down
        world.addGround(ground);

        // Trees on both sides of the hill. Each trunk is a wall.
        Triangles tree;
        addPart(tree, cylinderTriangles(0.3, 3, Color{95, 70, 50}, 16), {0, 1, 0});
        addPart(tree, coneTriangles(2, 5, Color{50, 105, 60}, 16), {0, 4.5, 0});
        ModelCopies trees(Model::fromTriangles(g, tree));
        while (trees.size() < 90) {
            double x = g.randomDouble(-70, 70);
            double z = g.randomDouble(-75, -8);
            if (abs(x) > 9) {
                trees.add({x, groundHeight(x, z), z});
            }
        }
        world.addWalls(trees, {{0, 1, 0}, {0.6, 3, 0.6}}); // the center and size of the trunk

        vector<Thing> crates = makeCrates(g, world, crateModel);
        vector<Thing> barrels;
        double        secondsToNext = 1;

        Vec3d    start{7, 1, 6}; // next to the wall of crates
        Object3d person(Model::fromTriangles(g, personShape()), start);
        Player3d player = world.addPlayer(person);

        OrbitCamera orbitCamera({0, 3, -4}, 26);
        orbitCamera.yaw = 0.8;
        orbitCamera.pitch = 0.25;
        FirstPersonCamera eyes;
        bool              isWalking = false; // or looking at all of it from outside

        while (g.draw()) {
            secondsToNext -= g.elapsedSeconds();
            if (secondsToNext <= 0 || g.onKeyPress('B')) {
                barrels.push_back(makeBarrel(g, world, barrelModel));
                secondsToNext = BarrelSeconds;
            }
            if (barrels.size() > MostBarrels) {
                barrels.erase(barrels.begin()); // its body leaves the world too
            }
            if (g.onKeyPress('R')) {
                crates.clear();
                crates = makeCrates(g, world, crateModel);
            }

            if (g.onKeyPress('V')) {
                isWalking = !isWalking;
                g.captureMouse(isWalking);
            }
            if (g.onKeyPress(Key::ESC)) {
                isWalking = false;
                g.captureMouse(false);
            }

            Ray ray; // to what the mouse points at, or what's in the middle when you walk
            if (isWalking) {
                eyes.update(g);
                player.walk(5 * walkDirection(g, eyes));
                if (g.onKeyPress(Key::Space)) {
                    player.jump(5);
                }
                ray = rayThrough(g, eyes, {g.width() / 2.0, g.height() / 2.0});
            }
            else {
                orbitCamera.update(g);
                player.walk({0, 0, 0});
                ray = rayThrough(g, orbitCamera, g.mousePos());
            }
            if (g.onMousePress(MouseButton::Left)) {
                if (Body3d body = world.bodyAt(ray)) {
                    body.applyImpulse(ray.direction.unit() * 8 * body.mass()); // it gets 8 m/s faster
                }
            }

            world.update(g.elapsedSeconds()); // moves everything

            if (player.pos().y < -20) {
                player.setPos(start); // walked off the edge of the land
            }
            player.place(person);
            if (isWalking) {
                eyes.lookFrom(person.pos + Vec3d{0, 0.75, 0});
                g.setCameraParams(eyes);
            }
            else {
                g.setCameraParams(orbitCamera);
                person.draw(g);
            }

            ground.draw(g);
            trees.draw(g);
            draw(g, crates);
            draw(g, barrels);

            if (isWalking) {
                g.text({20, 40}, 24, "Space: jump    Click: push    B: another barrel    R: build the wall again    V: look from outside", WHITE);
            }
            else {
                g.text({20, 40}, 24, "V: walk there    Click: push    B: another barrel    R: build the wall again", WHITE);
            }
        }
    }
    catch (const exception& e) {
        cerr << e.what() << endl;
        return 1;
    }
    return 0;
}
