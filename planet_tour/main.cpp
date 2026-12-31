// Looks at four planets, one after the other. Press the space bar for the next one, drag with the
// mouse to turn the camera, and use the wheel to zoom.
//
// The pictures of the planets are large, so this shows how to load files while a loading screen
// is drawn. With Image(g, "ocean.jpg"), the window would freeze until everything is loaded.
//
// F10 opens the graphics settings, where the player can turn off what makes a computer slow.

#include "game3d.h"
#include "graphics3d.h"
#include "settingspanel.h"

#include <exception>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace std;
using namespace mssm;

struct Planet {
    string   name;
    Object3d body;
};

int main()
{
    try {
        Graphics3d g("Planet Tour", 1200, 800);
        g.setLightParams({30, 15, 30}, WHITE);

        // These lines don't wait for the files
        const vector<string>   names{"ocean", "desert", "gas", "lava"};
        vector<Loading<Image>> files;
        for (const string& name : names) {
            files.push_back(Image::startLoading(g, name + ".jpg"));
        }

        // The loading screen. A real game could also move something here.
        while (g.numLoading() > 0 && g.draw()) {
            double part = 1 - static_cast<double>(g.numLoading()) / files.size();
            g.text({400, 380}, 30, "Loading...");
            g.rect({400, 400}, 400, 30, WHITE);
            g.rect({400, 400}, 400 * part, 30, WHITE, WHITE);
        }

        // Now get doesn't have to wait. If a file is missing, this is where the error comes from.
        vector<Planet> planets;
        for (size_t i = 0; i < files.size(); i++) {
            planets.push_back({names[i], Object3d(Model::sphere(g, 2, files[i].get()))});
        }

        OrbitCamera camera({0, 0, 0}, 7);
        size_t      current = 0;

        SettingsPanel settings(g); // F10 opens it

        while (g.draw()) {
            if (g.onKeyPress(Key::Space)) {
                current = (current + 1) % planets.size();
            }
            Planet& planet = planets[current];
            planet.body.turnLeft(0.2 * g.elapsedSeconds());

            camera.update(g);
            g.setCameraParams(camera);
            planet.body.draw(g);

            g.text({20, 40}, 28, "The " + planet.name + " planet");
            g.text({20, g.height() - 20.0}, 18, "Space: next planet    Drag: turn    Wheel: zoom    F10: settings", GREY);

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
