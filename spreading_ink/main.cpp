// Click on the map, and ink spreads from there. Then the paint flows in behind it. Press R to start
// again, and N for night.
//
// This shows effects, which are small shaders that a program draws rectangles with. They're in the
// assets folder: spreading_ink.wgsl and night.wgsl.

#include "graphics.h"

#include <algorithm>
#include <cmath>
#include <vector>

using namespace std;
using namespace mssm;

const double mapWidth = 1152;
const double mapHeight = 768;

// The map has 24 x 16 tiles, and there's one more on each side, because colors blend from one tile
// to the next
const int numColumns = 26;
const int numRows = 18;
const double tileSize = mapWidth / 24;

// How far each one is, from 0 to 1
struct Tile {
    double ink{0};
    double paint{0};
    double wet{1};
};

// The numbers for night.wgsl. A vec2f in the shader is two floats here.
struct Night {
    float width, height;
    float lampX, lampY;
    float darkness;
};

using Tiles = vector<Tile>;

void startAt(Tiles& tiles, Vec2d pos)
{
    int column = clamp(static_cast<int>(pos.x / tileSize) + 1, 0, numColumns - 1);
    int row = clamp(static_cast<int>(pos.y / tileSize) + 1, 0, numRows - 1);
    Tile& tile = tiles[row * numColumns + column];
    tile.ink = max(tile.ink, 0.4);
}

// A tile starts when one beside it has enough
Tiles spread(const Tiles& tiles, double seconds)
{
    Tiles result = tiles;
    for (int row = 0; row < numRows; row++) {
        for (int column = 0; column < numColumns; column++) {
            double inkBeside = 0;
            double paintBeside = 0;
            for (int y = max(row - 1, 0); y <= min(row + 1, numRows - 1); y++) {
                for (int x = max(column - 1, 0); x <= min(column + 1, numColumns - 1); x++) {
                    double part = x != column && y != row ? 0.75 : 1; // it's farther to a corner
                    inkBeside = max(inkBeside, tiles[y * numColumns + x].ink * part);
                    paintBeside = max(paintBeside, tiles[y * numColumns + x].paint * part);
                }
            }
            Tile& tile = result[row * numColumns + column];
            if (inkBeside > 0.3) {
                tile.ink = min(tile.ink + 2.5 * seconds, 1.0);
            }
            if (tile.ink == 1) {
                tile.paint = min(tile.paint + (paintBeside > 0.3 ? 1.8 : 0.4) * seconds, 1.0);
            }
            if (tile.paint == 1) {
                tile.wet = max(tile.wet - 0.7 * seconds, 0.0);
            }
        }
    }
    return result;
}

int main()
{
    Graphics g("Spreading ink", static_cast<int>(mapWidth), static_cast<int>(mapHeight));

    Effect ink(g, "spreading_ink.wgsl");
    Effect night(g, "night.wgsl", EffectBlend::light);

    Image paper(g, "paper.png");
    Image lines(g, "ink.png");
    Image paint(g, "paint.png");
    Image flow(g, "flow.png"); // paint gets to the bright parts first

    // One pixel for each tile. The effect makes it smooth, so the tiles don't show.
    Image state(g, numColumns, numRows, BLACK, true);

    Tiles tiles(numColumns * numRows);
    startAt(tiles, {260, 560});

    bool   isNight = false;
    double darkness = 0;

    while (g.draw()) {
        double seconds = min(g.elapsedSeconds(), 0.05);

        if (g.isMousePressed(MouseButton::Left)) {
            startAt(tiles, g.mousePos());
        }
        if (g.onKeyPress('R')) {
            tiles.assign(tiles.size(), Tile{});
        }
        if (g.onKeyPress('N')) {
            isNight = !isNight;
        }
        darkness = clamp(darkness + (isNight ? seconds : -seconds), 0.0, 1.0);

        tiles = spread(tiles, seconds);
        for (int i = 0; i < numColumns * numRows; i++) {
            state.setPixel(i % numColumns, i / numColumns, Color::fromDoubles(tiles[i].ink, tiles[i].paint, tiles[i].wet));
        }
        state.updatePixels();

        g.effect({0, 0}, g.width(), g.height(), ink, {paper, lines, paint, flow, state});

        if (darkness > 0) {
            Vec2d lamp = g.mousePos();
            Night settings{static_cast<float>(g.width()), static_cast<float>(g.height()),
                           static_cast<float>(lamp.x), static_cast<float>(lamp.y), static_cast<float>(darkness)};
            g.effect({0, 0}, g.width(), g.height(), night, {}, settings);
        }

        // This comes after the night, so it stays bright
        g.rect({0, g.height() - 32.0}, 400, 32, TRANSPARENT, Color(240, 230, 203));
        g.text({12, g.height() - 10.0}, 20, "Click: spread ink    R: start again    N: night", Color(90, 75, 55));
    }
}
