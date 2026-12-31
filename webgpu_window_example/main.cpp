#include <cmath>
#include <exception>
#include <format>
#include <iostream>
#include <vector>

#include "graphics.h"

using namespace mssm;

// Shapes and text with the WebGPU back end. To draw the same thing with NanoVG,
// change mssm_graphics_webgpu to mssm_graphics_nanovg in CMakeLists.txt.
int main()
{
    try {
        Graphics g("WebGPU shapes and text", 800, 600);
        g.setBackground(Color(20, 24, 40));

        while (g.draw()) {
            double t = g.timeSeconds();

            g.text({20, 50}, 36, "Shapes and text", WHITE);
            g.text({20, 80}, FontInfo::Light(18), "Move and click the mouse. Escape closes the window.", GREY);

            g.rect({20, 110}, 160, 100, WHITE, Color(60, 90, 160));
            g.ellipse({290, 160}, 160, 100, YELLOW, RED);
            g.polygon({{400, 210}, {460, 110}, {520, 210}}, WHITE, GREEN);
            g.pie({620, 160}, 100, 100, t, 5, WHITE, PURPLE);

            // A wave
            std::vector<Vec2d> wave;
            for (int x = 20; x < g.width() - 20; x += 4) {
                wave.push_back({x, 290 + 40 * std::sin(x * 0.02 + t * 3)});
            }
            g.polyline(wave, ORANGE);

            // Turning spokes, cut off by a clip rectangle
            g.pushClip(20, 360, 200, 200, false);
            g.rect({20, 360}, 200, 200, GREY);
            for (int i = 0; i < 24; i++) {
                double angle = t * 0.3 + i * M_PI / 12;
                g.line({120, 460}, {120 + 140 * std::cos(angle), 460 + 140 * std::sin(angle)}, CYAN);
            }
            g.popClip();

            // See-through circles
            for (int i = 0; i < 3; i++) {
                double angle = t + i * M_PI * 2 / 3;
                Color colors[] = {Color(255, 0, 0, 128), Color(0, 255, 0, 128), Color(0, 0, 255, 128)};
                g.ellipse({340 + 35 * std::cos(angle), 460 + 35 * std::sin(angle)}, 120, 120, TRANSPARENT, colors[i]);
            }

            Vec2d mouse = g.mousePos();
            bool pressed = g.isMousePressed(MouseButton::Left);
            g.ellipse(mouse, 20, 20, WHITE, pressed ? YELLOW : TRANSPARENT);
            g.text({460, 460}, 20, std::format("Mouse: {}, {}", mouse.x, mouse.y), WHITE);
            g.text({460, 490}, 20, std::format("Window: {} x {}", g.width(), g.height()), WHITE);

            if (g.onKeyPress(Key::ESC)) {
                break;
            }
        }
    }
    catch (const std::exception& e) {
        std::cerr << e.what() << std::endl;
        return 1;
    }
}
