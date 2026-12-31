// Balls that bounce from side to side, to see how smoothly things move on your monitor.
//
// There are three programs with this same code, one for each graphics back end. The folders
// next to this file only choose the back end.
//
// The top balls move by the time since the last frame, so they always have the same speed. The
// bottom ones move the same distance in every frame, so they go twice as fast on a monitor that
// is twice as fast, and slow down when frames take longer. The bars are the frame times.

#include "graphics.h"

#include <chrono>
#include <cmath>
#include <deque>
#include <format>
#include <string>
#include <thread>
#include <vector>

using namespace std;
using namespace mssm;

struct Ball {
    double y;
    double speed; // pixels per second, or per frame
    Color  color;
    double x{100};

    void move(double distance, double rightWall)
    {
        const double radius = 20;
        x += distance;
        // Not speed = -speed. That turns the ball around twice if it's still past the wall in the
        // next frame, which happens because frame times are never exactly the same.
        if (x < radius) {
            speed = abs(speed);
        }
        if (x > rightWall - radius) {
            speed = -abs(speed);
        }
    }

    void draw(Graphics& g) const { g.ellipse({x, y}, 40, 40, color, color); }
};

int main()
{
    Graphics g("Bouncing Balls: " BACK_END, 1000, 600);
    g.setBackground(Color{20, 24, 40});

    vector<Ball> byTime{{90, 150, YELLOW}, {140, 300, YELLOW}, {190, 600, YELLOW}};
    vector<Ball> byFrame{{280, 2.5, GREEN}, {330, 5, GREEN}, {380, 10, GREEN}}; // the same at 60 frames per second

    deque<double> frameTimes; // in milliseconds, the newest last

    while (g.draw()) {
        for (Ball& ball : byTime) {
            ball.move(ball.speed * g.elapsedSeconds(), g.width());
            ball.draw(g);
        }
        for (Ball& ball : byFrame) {
            ball.move(ball.speed, g.width());
            ball.draw(g);
        }
        g.text({20, 55}, 20, "Moved by elapsed time", YELLOW);
        g.text({20, 245}, 20, "Moved a fixed step per frame", GREEN);

        // The bars, and a line for 60 frames per second
        frameTimes.push_back(g.elapsedMs());
        if (frameTimes.size() > 240) {
            frameTimes.pop_front();
        }
        const double bottom = g.height() - 20;
        const double pixelsPerMs = 3;
        double total = 0;
        double longest = 0;
        for (size_t i = 0; i < frameTimes.size(); i++) {
            double ms = frameTimes[i];
            double height = min(ms, 40.0) * pixelsPerMs;
            g.rect({20 + i * 4.0, bottom - height}, 3, height, TRANSPARENT, ms > 25 ? RED : GREY);
            total += ms;
            longest = max(longest, ms);
        }
        g.line({20, bottom - 1000 / 60.0 * pixelsPerMs}, {20 + 240 * 4.0, bottom - 1000 / 60.0 * pixelsPerMs}, WHITE);

        double average = total / frameTimes.size();
        g.text({20, 440}, 20, format("{}: {:.0f} frames per second. Frames take {:.1f} ms, and the longest took {:.1f} ms.",
                                     BACK_END, 1000 / average, average, longest), WHITE);

        // How far the ring is behind the mouse pointer shows the input lag
        g.ellipse(g.mousePos(), 30, 30, WHITE);
        g.text({g.width() - 20.0, 30}, 16, "Space: one slow frame. The ring follows the mouse. Escape: close.", GREY, HAlign::right);

        if (g.onKeyPress(Key::Space)) {
            this_thread::sleep_for(chrono::milliseconds(80));
        }
        if (g.onKeyPress(Key::ESC)) {
            break;
        }
    }
}
