// A small game with widgets on top of it: click on the ball to score. The buttons at the bottom
// change how the widgets look, and F10 opens the graphics settings.
//
// Each widget is tied to a variable. Moving the slider changes speed, and changing speed
// in the program moves the slider. The & gives the widget the variable itself, not a copy.

#include "graphics.h"
#include "settingspanel.h"
#include "widgets.h"

#include <cmath>
#include <string>

using namespace std;
using namespace mssm;

int main()
{
    Graphics g("Widgets Example", 1024, 768);

    double speed = 3;
    int    size  = 40;
    bool   trail = true;
    string name  = "Player 1";
    int    score = 0;
    int    framesPerSecond = 0;
    Theme  theme = Theme::dark();

    Widgets ui(g, Corner::topLeft, VStack{
        Heading{"Click the ball"},
        Label{"Score", &score},
        Separator{},
        Slider{"Speed", &speed, 0, 10},
        Slider{"Size", &size, 10, 100},
        CheckBox{"Show trail", &trail},
        TextBox{"Name", &name},
        MainButton{"Restart", [&] { score = 0; }},
        Separator{},
        Label{"Theme"},
        HStack{
            Button{"Dark", [&] { theme = Theme::dark(); }},
            Button{"Light", [&] { theme = Theme::light(); }},
        },
        HStack{
            Button{"Parchment", [&] { theme = Theme::parchment(); }},
            Button{"Arcade", [&] { theme = Theme::arcade(); }},
        },
        // These draw the widgets with pictures
        HStack{
            Button{"Wood", [&] { theme = Theme::wood(g); }},
            Button{"Stone", [&] { theme = Theme::stone(g); }},
            Button{"Pixel", [&] { theme = Theme::pixel(g); }},
        },
        Separator{},
        Label{"Frames per second", &framesPerSecond},
    });

    // The player opens this with F10. It saves what they choose for the next time.
    SettingsPanel settings(g);

    double angle = 0;

    int    frames = 0; // since countStart
    double countStart = g.timeSeconds();

    // Where the ball is at a given angle
    auto ballPos = [&](double a) {
        return Vec2d{g.width() * 0.6 + 280 * cos(a), g.height() * 0.5 + 220 * sin(2 * a)};
    };

    while (g.draw()) {
        if (!g.isDrawable()) {
            continue; // skip drawing (minimized?)
        }

        // Count the frames of each half second. Turn off vsync in the settings to see it go up.
        // The ball still moves at the same speed, because it uses elapsedSeconds.
        frames++;
        double counted = g.timeSeconds() - countStart;
        if (counted >= 0.5) {
            framesPerSecond = static_cast<int>(round(frames / counted));
            frames = 0;
            countStart = g.timeSeconds();
        }

        angle += speed * 0.3 * g.elapsedSeconds();
        Vec2d ball = ballPos(angle);

        // Without usesMouse, clicking on a widget would also be a click in the game
        if (g.onMousePress(MouseButton::Left) && !ui.usesMouse()) {
            if ((g.mousePos() - ball).magnitude() < size) {
                score++;
            }
        }

        // Without usesKeyboard, typing a space in the name would also pause the game
        if (g.onKeyPress(Key::Space) && !ui.usesKeyboard()) {
            speed = speed > 0 ? 0 : 3;
        }

        if (trail) {
            for (int i = 1; i <= 20; i++) {
                g.ellipse(ballPos(angle - i * 0.04), size, size, TRANSPARENT, Color{255, 255, 0, 80 - 4 * i});
            }
        }
        g.ellipse(ball, size * 2, size * 2, WHITE, YELLOW);
        g.text({g.width() - 20.0, g.height() - 50.0}, 24, name + ": " + to_string(score), WHITE, HAlign::right);
        g.text({g.width() - 20.0, g.height() - 20.0}, 18, "Click on the ball. Space stops it. F10 opens the settings.", GREY, HAlign::right);

        ui.setTheme(theme);
        settings.setTheme(theme);
        ui.draw(); // after the game, so it's on top
        settings.draw(); // last, so it's on top of everything
    }

    return 0;
}
