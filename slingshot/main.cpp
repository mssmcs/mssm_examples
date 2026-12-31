// Pop the green balls. Pull the red one back with the mouse, and let go. A green ball pops when
// something hits it hard, or when it falls hard. R starts again.
//
// This shows the physics2d library. The world moves the crates, planks and balls, and the
// program only asks where they are and how hard they were hit.

#include "graphics.h"
#include "physics2d.h"

#include <exception>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace std;
using namespace mssm;

const Vec2d  gravity{0, 800};
const Vec2d  slingPos{200, 480};
const double groundY = 620;
const double maxPull = 130; // pixels
const double power = 8;     // the ball's speed for each pixel that it's pulled back
const double popSpeed = 220;

// Everything that starts over with a new game
struct Game {
    World2d        world{gravity};
    vector<Body2d> crates;
    vector<Body2d> planks;
    vector<Body2d> targets;
    vector<Body2d> shots; // the balls that were thrown
    int            shotsLeft{5};

    Game();
    void addTower(double x, int floors);
};

Game::Game()
{
    world.addWall({{-1000, groundY}, 4000, 200});
    addTower(720, 1);
    addTower(880, 3);
    addTower(1060, 2);
}

// Each floor is two crates with a plank on top. A green ball is on the highest one.
void Game::addTower(double x, int floors)
{
    double y = groundY; // the top of what's there so far
    for (int i = 0; i < floors; i++) {
        crates.push_back(world.addBox(Box{{x - 50, y - 60}, 30, 60}));
        crates.push_back(world.addBox(Box{{x + 20, y - 60}, 30, 60}));
        planks.push_back(world.addBox(Box{{x - 60, y - 75}, 120, 15}, 0.7));
        y -= 75;
    }
    targets.push_back(world.addCircle(Circle{{x, y - 18}, 18}, 0.5));
}

// Where a ball goes that's thrown from pos: pos + v t + 1/2 g t^2
void drawPath(Canvas2d& g, Vec2d pos, Vec2d velocity)
{
    for (int i = 1; i < 15; i++) {
        double t = i * 0.06;
        Vec2d  p = pos + velocity * t + gravity * (0.5 * t * t);
        g.ellipse(p, 5, 5, TRANSPARENT, WHITE);
    }
}

int main()
{
    try {
        Graphics g("Slingshot", 1200, 700);
        g.setBackground(Color{90, 150, 200});

        Game game;
        bool isPulling = false;

        while (g.draw()) {
            if (!g.isDrawable()) {
                continue; // skip drawing (minimized?)
            }

            if (g.onKeyPress('R')) {
                game = Game{};
                isPulling = false;
            }

            // Pull the ball back, and let go
            Vec2d pull; // from the sling to the ball
            if (isPulling) {
                pull = g.mousePos() - slingPos;
                if (pull.magnitude() > maxPull) {
                    pull = pull.unit() * maxPull;
                }
            }
            Vec2d ballPos = slingPos + pull;
            Vec2d throwVelocity = pull * -power;

            if (g.onMousePress(MouseButton::Left) && game.shotsLeft > 0) {
                isPulling = (g.mousePos() - slingPos).magnitude() < 60;
            }
            if (g.onMouseRelease(MouseButton::Left) && isPulling) {
                isPulling = false;
                Body2d ball = game.world.addCircle(Circle{ballPos, 20}, 3);
                ball.setBounce(0.3);
                ball.setVelocity(throwVelocity);
                game.shots.push_back(ball);
                game.shotsLeft--;
            }

            game.world.update(g.elapsedSeconds());

            // Erasing a body takes it out of the world
            erase_if(game.targets, [](const Body2d& target) { return target.hitSpeed() > popSpeed; });

            // Draw
            g.rect({0, groundY}, g.width(), g.height() - groundY, TRANSPARENT, Color{80, 140, 70});
            game.world.drawWalls(g, WHITE);
            for (const Body2d& crate : game.crates) {
                crate.draw(g, Color{110, 70, 30}, Color{190, 130, 70});
            }
            for (const Body2d& plank : game.planks) {
                plank.draw(g, Color{110, 70, 30}, Color{225, 180, 110});
            }
            for (const Body2d& target : game.targets) {
                target.draw(g, Color{20, 90, 30}, Color{90, 210, 90});
            }
            for (const Body2d& shot : game.shots) {
                shot.draw(g, Color{100, 20, 20}, Color{220, 60, 50});
            }

            // The sling, with the next ball
            Color wood{80, 50, 30};
            g.rect(slingPos + Vec2d{-6, 10}, 12, groundY - slingPos.y - 10, wood, wood);
            if (game.shotsLeft > 0) {
                g.line(slingPos + Vec2d{0, 10}, ballPos, wood);
                g.ellipse(ballPos, 40, 40, Color{100, 20, 20}, Color{220, 60, 50});
            }
            if (isPulling) {
                drawPath(g, ballPos, throwVelocity);
            }

            g.text({20, 40}, 28, "Balls left: " + to_string(game.shotsLeft));
            string message = "Pull the red ball back, and let go";
            if (game.targets.empty()) {
                message = "You popped them all! Press R to play again";
            }
            else if (game.shotsLeft == 0 && game.shots.back().isResting()) {
                message = "Out of balls. Press R to try again";
            }
            g.text({g.width() / 2.0, 40}, 28, message, WHITE, HAlign::center);
        }
    }
    catch (const exception& e) {
        cerr << "FATAL ERROR: " << e.what() << endl;
        ofstream("error.log") << "FATAL ERROR: " << e.what() << endl;
        return -1;
    }

    return 0;
}
