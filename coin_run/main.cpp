// Collect all the coins and get to the flag before the time is up. Move with the
// arrow keys and jump with space, or use the left stick and the A button of a game controller.
//
// This shows more of the 2D game kit: a tile map, a camera that follows the hero, and a
// timer. Change the level by typing over it below.

#include "game2d.h"
#include "graphics.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

using namespace std;
using namespace mssm;

// H is where the hero starts, o is a coin, and F is the flag. The rest are tiles.
// The hero can jump 3 tiles high and across a gap of 4 tiles.
const vector<string> levelRows{
    "............................................................",
    "............................................................",
    ".......................................oo...................",
    ".......................................==...................",
    "............ooo...................oooo...........oo.........",
    "............===...................====...........==.........",
    ".......ooo.............o.....o.o............................",
    ".......===.....o.......#.....=.=.........o...===............",
    "......................#d.............................#......",
    "..H..................#dd..oo......ooo.........o.....#d#..F..",
    "##############...############...########...#################",
    "dddddddddddddd...dddddddddddd...dddddddd...ddddddddddddddddd",
};

const double tileSize = 48;
const double timeLimit = 60;

enum class State { playing, won, lost };

int main()
{
    Graphics g("Coin Run", 960, 576);
    g.setBackground(Color{120, 180, 220});

    SpriteSheet tiles(g, "tiles.png", 16, 16, ImageStyle::pixelArt); // 0 grass, 1 dirt, 2 brick, 3 to 6 a coin, 7 the flag
    SpriteSheet heroSheet(g, "hero.png", 12, 16, ImageStyle::pixelArt);

    Animation stand{0, 0};
    Animation walk{1, 4, 10}; // frames 1 to 4, 10 per second
    Animation jump{5, 5};
    Animation spin{3, 6, 8};

    TileMap level(tiles, tileSize, {{'#', 0}, {'d', 1}, {'=', 2}, {'F', 7}}, levelRows);
    level.setSolid("#d=");

    // Take the letters that are sprites out of the level
    const Vec2d         start = level.take('H').at(0);
    const vector<Vec2d> coinSpots = level.take('o');

    Sprite hero(heroSheet, start);
    hero.scale = 3;
    bool standing = false;

    vector<Sprite> coins;
    auto resetCoins = [&] {
        coins.clear();
        for (Vec2d spot : coinSpots) {
            Sprite coin(tiles, spot);
            coin.scale = 2;
            coin.play(spin);
            coins.push_back(coin);
        }
    };
    resetCoins();

    Timer    timeUp = Timer::after(timeLimit);
    State    state = State::playing;
    Camera2d camera(g);

    while (g.draw()) {
        if (!g.isDrawable()) {
            continue; // skip drawing (minimized?)
        }
        double seconds = min(g.elapsedSeconds(), 0.1); // no big jump after the window was dragged

        if (state == State::playing) {
            // Move the hero
            hero.velocity.x = 250 * moveDirection(g).x;
            if (hero.velocity.x != 0) {
                hero.flipX = hero.velocity.x < 0;
            }
            if (standing && (g.isKeyPressed(Key::Space) || g.gamepad().isPressed(PadButton::A))) {
                hero.velocity.y = -700;
            }
            hero.velocity.y += 1500 * seconds; // gravity

            bool running = hero.velocity.x != 0;
            standing = hero.update(seconds, level).bottom; // the level stops it
            hero.play(!standing ? jump : running ? walk : stand);

            // Stay between the ends of the level, and go back to the start after falling out
            Box world = level.bounds();
            hero.pos.x = clamp(hero.pos.x, hero.width() / 2, world.w - hero.width() / 2);
            if (hero.pos.y > world.h + 200) {
                hero.pos = start;
                hero.velocity = {0, 0};
            }

            erase_if(coins, [&](const Sprite& coin) { return hero.touches(coin); });

            if (coins.empty() && level.at(hero.pos) == 'F') {
                state = State::won;
            }
            else if (timeUp.update(seconds)) {
                state = State::lost;
            }
        }
        else if (g.onKeyPress(Key::ENTER) || g.gamepad().onPress(PadButton::Start)) {
            hero.pos = start;
            hero.velocity = {0, 0};
            resetCoins();
            timeUp.restart();
            state = State::playing;
        }

        for (Sprite& coin : coins) {
            coin.update(seconds);
        }

        camera.glideTo(hero.pos, seconds);
        camera.keepInside(level.bounds());

        // Draw the world with the camera
        level.draw(camera);
        camera.text({tileSize, 8 * tileSize}, 20, "Get all the coins, then the flag!", WHITE, HAlign::left);
        for (const Sprite& coin : coins) {
            coin.draw(camera);
        }
        hero.draw(camera);

        // Draw the rest with g, so that it stays in place
        int collected = static_cast<int>(coinSpots.size() - coins.size());
        g.text({20, 40}, 30, "Coins: " + to_string(collected) + " of " + to_string(coinSpots.size()));
        g.text({g.width() - 20.0, 40}, 30, "Time: " + to_string(static_cast<int>(ceil(timeUp.secondsLeft()))), WHITE, HAlign::right);

        if (state != State::playing) {
            string message = state == State::won ? "You did it!" : "Time's up!";
            g.text({g.width() / 2.0, g.height() / 3.0}, 40, message + " Press enter or Start to play again.", WHITE, HAlign::center);
        }
    }

    return 0;
}
