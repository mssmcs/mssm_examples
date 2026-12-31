// Catch the fruit, but not the bombs. Move with the left and right arrow keys, or
// the left stick of a game controller.
//
// This shows the 2D game kit: sprites, animations and collisions. The pictures are in the
// assets folder. Each is one image with several frames side by side.

#include "game2d.h"
#include "graphics.h"

#include <algorithm>
#include <string>
#include <vector>

using namespace std;
using namespace mssm;

// A falling thing is a sprite that also knows whether it's a bomb
struct Falling : Sprite {
    bool isBomb{false};
    using Sprite::Sprite; // it's made the same way as a sprite
};

int main()
{
    Graphics g("Catch the Fruit", 800, 600);
    g.setBackground(Color{120, 180, 220});

    SpriteSheet catcherSheet(g, "catcher.png", 24, 24, ImageStyle::pixelArt);
    SpriteSheet fruitSheet(g, "fruit.png", 16, 16, ImageStyle::pixelArt); // 0 to 3 are fruit, 4 to 7 a bomb

    Animation stand{0, 0};
    Animation walk{1, 4, 10}; // frames 1 to 4, 10 per second
    Animation fuse{4, 7, 12};

    Sprite catcher(catcherSheet, {400, 0});
    catcher.scale = 4;

    vector<Falling> things;
    double untilNext = 0; // seconds until the next thing falls
    double fallSpeed = 150;
    int    score = 0;
    int    lives = 3;

    while (g.draw()) {
        if (!g.isDrawable()) {
            continue; // skip drawing (minimized?)
        }
        double seconds = min(g.elapsedSeconds(), 0.1); // no big jump after the window was dragged
        double groundY = g.height() - 40;

        if (lives > 0) {
            // Move the catcher
            catcher.velocity.x = 400 * moveDirection(g).x;
            if (catcher.velocity.x != 0) {
                catcher.play(walk);
                catcher.flipX = catcher.velocity.x < 0;
            }
            else {
                catcher.play(stand);
            }
            catcher.update(seconds);
            catcher.pos.x = clamp(catcher.pos.x, 0.0, static_cast<double>(g.width()));
            catcher.pos.y = groundY - catcher.height() / 2;

            // Drop something new, a little faster each time
            untilNext -= seconds;
            if (untilNext <= 0) {
                untilNext = 120 / fallSpeed;
                fallSpeed += 3;

                Falling thing(fruitSheet, Vec2d{g.randomInt(40, g.width() - 40), -30});
                thing.scale = 3;
                thing.hitScale = 0.8;
                thing.velocity = {0, fallSpeed};
                thing.isBomb = g.randomInt(1, 4) == 1;
                if (thing.isBomb) {
                    thing.play(fuse);
                }
                else {
                    thing.showFrame(g.randomInt(0, 3));
                }
                things.push_back(thing);
            }

            for (Falling& thing : things) {
                thing.update(seconds);
                if (!thing.isBomb) {
                    thing.angle += 2 * seconds;
                }
            }

            // The basket is the top third of the catcher
            Box basket = catcher.box();
            basket.h /= 3;

            erase_if(things, [&](const Falling& thing) {
                if (touches(thing.circle(), basket)) {
                    if (thing.isBomb) {
                        lives--;
                    }
                    else {
                        score++;
                    }
                    return true;
                }
                return thing.pos.y > groundY; // missed
            });
        }
        else if (g.onKeyPress(Key::Space) || g.gamepad().onPress(PadButton::A)) {
            things.clear();
            fallSpeed = 150;
            score = 0;
            lives = 3;
        }

        g.rect({0, groundY}, g.width(), g.height() - groundY, TRANSPARENT, Color{90, 150, 70});
        for (const Falling& thing : things) {
            thing.draw(g);
        }
        catcher.draw(g);

        g.text({20, 40}, 30, "Score: " + to_string(score));
        g.text({g.width() - 20.0, 40}, 30, "Lives: " + to_string(max(lives, 0)), WHITE, HAlign::right);
        if (lives <= 0) {
            g.text({g.width() / 2.0, g.height() / 2.0}, 40, "Game over! Press space or A to play again.", WHITE, HAlign::center);
        }
    }

    return 0;
}
