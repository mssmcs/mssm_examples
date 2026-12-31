// Find all of the gems. Turn with left and right, walk with up and down, and jump with the
// space bar. A game controller works too, with the left stick and the A button.
//
// This shows the 3D game kit: models from files, a character that runs and jumps, walls that
// stop things, and a camera that follows the player. The models are in the assets folder. See credits.txt there.
//
// F10 opens the graphics settings, where the player can turn off what makes a computer slow.

#include "game3d.h"
#include "graphics3d.h"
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

// Puts a model's bottom at a height. pos is the center of an object, not its feet.
Object3d standing(const Model& model, double x, double z, double height = 0)
{
    return Object3d(model, {x, height + model.size().y / 2, z});
}

// The animations came with the model. See knight.animations() for the names of all of them.
void animate(Object3d& player, double forwardSpeed, bool onGround, bool hasWon)
{
    player.animationSpeed = 1;
    if (!onGround) {
        player.play("Jump_Idle");
    }
    else if (abs(forwardSpeed) > 0.5) {
        player.play(abs(forwardSpeed) > 3 ? "Running_A" : "Walking_A");
        player.animationSpeed = forwardSpeed > 0 ? 1 : -1; // the same steps, but backward
    }
    else {
        player.play(hasWon ? "Cheer" : "Idle");
    }
}

int main()
{
    try {
        Graphics3d g("Gem Hunt", 1200, 800);
        g.setBackground(Color{40, 50, 80});
        g.setLightParams({20, 40, 30}, Color{255, 245, 225});
        g.setShadowDistance(40); // how far from the camera there are shadows
        g.setAmbientOcclusion(1); // darker corners, up to 1 from where things meet

        // The room is 32 wide and deep, with the middle of its floor at {0, 0, 0}
        vector<Object3d> scenery; // everything that doesn't move
        vector<Cuboid>   walls;   // what stops the player

        Model tile = Model::load(g, "floor.glb");
        for (int x = -14; x <= 14; x += 4) {
            for (int z = -14; z <= 14; z += 4) {
                scenery.push_back(standing(tile, x, z, -tile.size().y));
            }
        }
        walls.push_back({{0, -1, 0}, {40, 2, 40}}); // the ground, 2 units thick

        Model fence = Model::load(g, "barrier.glb");
        Model sideFence = fence.turned(numbers::pi / 2);
        for (int i = -14; i <= 14; i += 4) {
            scenery.push_back(standing(fence, i, -16));
            scenery.push_back(standing(fence, i, 16));
            scenery.push_back(standing(sideFence, -16, i));
            scenery.push_back(standing(sideFence, 16, i));
        }
        // These are much higher than the fence, so that nobody can jump over it
        walls.push_back({{0, 10, -16}, {34, 20, 0.5}});
        walls.push_back({{0, 10, 16}, {34, 20, 0.5}});
        walls.push_back({{-16, 10, 0}, {0.5, 20, 34}});
        walls.push_back({{16, 10, 0}, {0.5, 20, 34}});

        Model wall = Model::load(g, "wall.glb");
        Model sideWall = wall.turned(numbers::pi / 2);
        Model box = Model::load(g, "box_large.glb");
        Model barrel = Model::load(g, "barrel_large.glb");
        vector<Object3d> obstacles{
            standing(wall, -6, -6), standing(wall, -10, -6), standing(sideWall, 8, -8), standing(sideWall, 8, -12),
            standing(wall, 8, 6), standing(box, -4, 4), standing(box, -5.6, 4.3), standing(box, -4.8, 4.1, 1.5),
            standing(box, 4, -3), standing(box, 11, 9), standing(barrel, 12.5, -13), standing(barrel, -13, 12),
            standing(barrel, -11, 13), standing(barrel, 0, -13),
        };
        for (const Object3d& obstacle : obstacles) {
            scenery.push_back(obstacle);
            walls.push_back(obstacle.box());
        }

        // Some of the gems are on top of things
        Model gemModel = Model::load(g, "gem.obj", 0.9);
        vector<Object3d> allGems;
        for (Vec3d spot : {Vec3d{-8, 1, -9}, Vec3d{12, 1, -10}, Vec3d{4, 2.5, -3}, Vec3d{-4.8, 4, 4.1}, Vec3d{8, 1, 9},
                           Vec3d{-13, 1, 0}, Vec3d{0, 3, -13}, Vec3d{13, 1, 2}, Vec3d{0, 1, 12}, Vec3d{-14, 1, 14}}) {
            allGems.emplace_back(gemModel, spot);
        }
        vector<Object3d> gems = allGems;

        Model    knight = Model::load(g, "knight.glb", 2);
        Object3d player = standing(knight, 0, 0);
        double   timePlayed = 0;
        bool     onGround = false;

        FollowCamera camera;

        SettingsPanel settings(g); // F10 opens it

        while (g.draw()) {
            if (!g.isDrawable()) {
                continue; // skip drawing (minimized?)
            }
            double seconds = min(g.elapsedSeconds(), 0.1);

            // Turn and walk
            Vec2d move = moveDirection(g);
            player.turnLeft(-2.5 * move.x * seconds);
            double forwardSpeed = -6 * move.y; // up is negative on the screen
            Vec3d walk = player.forward() * forwardSpeed;
            player.velocity.x = walk.x;
            player.velocity.z = walk.z;

            // Jump and fall
            player.velocity.y -= 25 * seconds;
            if (onGround && (g.onKeyPress(Key::Space) || g.gamepad().onPress(PadButton::A))) {
                player.velocity.y = 11;
            }
            onGround = player.update(seconds, walls).bottom;
            animate(player, forwardSpeed, onGround, gems.empty());

            for (Object3d& gem : gems) {
                gem.turnLeft(2 * seconds);
            }
            erase_if(gems, [&](const Object3d& gem) { return player.touches(gem); });

            if (!gems.empty()) {
                timePlayed += seconds;
            }
            else if (g.onKeyPress(Key::ENTER) || g.gamepad().onPress(PadButton::Start)) {
                gems = allGems;
                player = standing(knight, 0, 0);
                camera.jumpTo(player);
                timePlayed = 0;
            }

            camera.follow(player, seconds);
            g.setCameraParams(camera);
            for (const Object3d& thing : scenery) {
                thing.draw(g);
            }
            for (const Object3d& gem : gems) {
                gem.draw(g);
            }
            player.draw(g);

            // 2D shapes and text go on top
            g.text({20, 40}, 30, format("Gems left: {}", gems.size()));
            g.text({20, 75}, 22, format("Time: {:.1f}", timePlayed));
            if (gems.empty()) {
                g.text({g.width() / 2.0, 200}, 50, "You found them all!", YELLOW, HAlign::center);
                g.text({g.width() / 2.0, 250}, 24, "Press Enter to play again", WHITE, HAlign::center);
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
