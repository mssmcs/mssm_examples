#include "CaWorldInit.h"

#include "CaSeededRng.h"

#include <algorithm>
#include <cmath>
#include <unordered_map>
#include <utility>

namespace {

void resolveAnchor(const CaWorldInit& init, int gridW, int gridH, int& anchorX, int& anchorY)
{
    if (init.anchor == "absolute") {
        anchorX = init.x;
        anchorY = init.y;
        return;
    }

    anchorX = gridW / 2;
    anchorY = gridH / 2;
}

void fillRandomRect(Grid<char>& grid,
                    int startX,
                    int startY,
                    int rectW,
                    int rectH,
                    double pctLive,
                    CaSeededRng& rng)
{
    const int gridW = grid.width();
    const int gridH = grid.height();

    for (int y = startY; y < startY + rectH; ++y) {
        for (int x = startX; x < startX + rectW; ++x) {
            if (grid.isValidPos(x, y)) {
                grid.set(x, y, rng.chance(pctLive) ? 1 : 0);
            }
        }
    }
}

void applySymmetricD4Odd(Grid<char>& grid, int cx, int cy, double pctLive, CaSeededRng& rng)
{
    const int maxDx = cx;
    const int maxDy = cy;

    auto applySymmetric = [&](int dx, int dy, char value) {
        auto setIfValid = [&](int x, int y) {
            if (grid.isValidPos(x, y)) {
                grid.set(x, y, value);
            }
        };
        setIfValid(cx + dx, cy + dy);
        setIfValid(cx - dx, cy + dy);
        setIfValid(cx + dx, cy - dy);
        setIfValid(cx - dx, cy - dy);
        if (dx != dy) {
            setIfValid(cx + dy, cy + dx);
            setIfValid(cx - dy, cy + dx);
            setIfValid(cx + dy, cy - dx);
            setIfValid(cx - dy, cy - dx);
        }
    };

    for (int dy = 0; dy <= maxDy; ++dy) {
        for (int dx = 0; dx <= maxDx; ++dx) {
            applySymmetric(dx, dy, rng.chance(pctLive) ? 1 : 0);
        }
    }
}

void applySymmetricD4Even(Grid<char>& grid, double pctLive, CaSeededRng& rng)
{
    const int n = grid.width();
    const auto mx = [n](int v) { return n - 1 - v; };

    auto applyOrbit = [&](int i, int j, char value) {
        auto setIfValid = [&](int x, int y) {
            if (grid.isValidPos(x, y)) {
                grid.set(x, y, value);
            }
        };
        setIfValid(i, j);
        setIfValid(mx(i), j);
        setIfValid(i, mx(j));
        setIfValid(mx(i), mx(j));
        setIfValid(j, i);
        setIfValid(mx(j), i);
        setIfValid(j, mx(i));
        setIfValid(mx(j), mx(i));
    };

    auto canonicalD4 = [&](int i, int j) {
        int bestI = i;
        int bestJ = j;
        auto consider = [&](int x, int y) {
            if (x < bestI || (x == bestI && y < bestJ)) {
                bestI = x;
                bestJ = y;
            }
        };
        consider(mx(i), j);
        consider(i, mx(j));
        consider(mx(i), mx(j));
        consider(j, i);
        consider(mx(j), i);
        consider(j, mx(i));
        consider(mx(j), mx(i));
        return std::pair<int, int>{bestI, bestJ};
    };

    for (int j = 0; j < n; ++j) {
        for (int i = 0; i < n; ++i) {
            const auto canonical = canonicalD4(i, j);
            if (i != canonical.first || j != canonical.second) {
                continue;
            }
            applyOrbit(i, j, rng.chance(pctLive) ? 1 : 0);
        }
    }
}

void applySymmetricC4Odd(Grid<char>& grid, int cx, int cy, double pctLive, CaSeededRng& rng)
{
    auto canonicalC4 = [](int dx, int dy) {
        int bestDx = dx;
        int bestDy = dy;
        auto consider = [&](int ndx, int ndy) {
            if (ndx < bestDx || (ndx == bestDx && ndy < bestDy)) {
                bestDx = ndx;
                bestDy = ndy;
            }
        };
        consider(-dy, dx);
        consider(-dx, -dy);
        consider(dy, -dx);
        return std::pair<int, int>{bestDx, bestDy};
    };

    auto applyRotational = [&](int dx, int dy, char value) {
        auto setIfValid = [&](int x, int y) {
            if (grid.isValidPos(x, y)) {
                grid.set(x, y, value);
            }
        };
        setIfValid(cx + dx, cy + dy);
        setIfValid(cx - dy, cy + dx);
        setIfValid(cx - dx, cy - dy);
        setIfValid(cx + dy, cy - dx);
    };

    const int gridW = grid.width();
    const int gridH = grid.height();
    for (int y = 0; y < gridH; ++y) {
        for (int x = 0; x < gridW; ++x) {
            const int dx = x - cx;
            const int dy = y - cy;
            const auto canonical = canonicalC4(dx, dy);
            if (dx != canonical.first || dy != canonical.second) {
                continue;
            }
            applyRotational(dx, dy, rng.chance(pctLive) ? 1 : 0);
        }
    }
}

void applySymmetricC4Even(Grid<char>& grid, double pctLive, CaSeededRng& rng)
{
    const int n = grid.width();
    const auto mx = [n](int v) { return n - 1 - v; };

    auto applyOrbit = [&](int i, int j, char value) {
        auto setIfValid = [&](int x, int y) {
            if (grid.isValidPos(x, y)) {
                grid.set(x, y, value);
            }
        };
        setIfValid(i, j);
        setIfValid(j, mx(i));
        setIfValid(mx(i), mx(j));
        setIfValid(mx(j), i);
    };

    auto canonicalC4 = [&](int i, int j) {
        int bestI = i;
        int bestJ = j;
        auto consider = [&](int x, int y) {
            if (x < bestI || (x == bestI && y < bestJ)) {
                bestI = x;
                bestJ = y;
            }
        };
        consider(j, mx(i));
        consider(mx(i), mx(j));
        consider(mx(j), i);
        return std::pair<int, int>{bestI, bestJ};
    };

    for (int j = 0; j < n; ++j) {
        for (int i = 0; i < n; ++i) {
            const auto canonical = canonicalC4(i, j);
            if (i != canonical.first || j != canonical.second) {
                continue;
            }
            applyOrbit(i, j, rng.chance(pctLive) ? 1 : 0);
        }
    }
}

void blitPattern(Grid<char>& grid, int anchorX, int anchorY, int width, int height, const std::vector<char>& cells)
{
    const int startX = anchorX - width / 2;
    const int startY = anchorY - height / 2;

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const int gx = startX + x;
            const int gy = startY + y;
            if (grid.isValidPos(gx, gy)) {
                grid.set(gx, gy, cells[static_cast<size_t>(y * width + x)]);
            }
        }
    }
}

void blitLiveBounds(Grid<char>& grid, const CaWorldInit& init)
{
    if (init.lbWidth <= 0 || init.lbHeight <= 0) {
        return;
    }

    const int expected = init.lbWidth * init.lbHeight;
    if (static_cast<int>(init.cells.size()) != expected) {
        return;
    }

    for (int y = 0; y < init.lbHeight; ++y) {
        for (int x = 0; x < init.lbWidth; ++x) {
            const int gx = init.lbX + x;
            const int gy = init.lbY + y;
            if (grid.isValidPos(gx, gy)) {
                grid.set(gx, gy, init.cells[static_cast<size_t>(y * init.lbWidth + x)]);
            }
        }
    }
}

void blitStampGrid(Grid<char>& grid, int anchorX, int anchorY, const Grid<char>& stamp)
{
    const int stampSize = stamp.width();
    const int startX = anchorX - stampSize / 2;
    const int startY = anchorY - stampSize / 2;

    for (int y = 0; y < stamp.height(); ++y) {
        for (int x = 0; x < stamp.width(); ++x) {
            const int gx = startX + x;
            const int gy = startY + y;
            if (grid.isValidPos(gx, gy)) {
                grid.set(gx, gy, stamp.get(x, y));
            }
        }
    }
}

int resolveSymmetricStampSize(int extent)
{
    if (extent >= 4 && extent <= 32) {
        return extent;
    }
    return 9;
}

} // namespace

bool resolveLegacyPatternId(const std::string& patternId, int& width, int& height, std::vector<char>& cells)
{
    static const std::unordered_map<std::string, std::vector<char>> legacyPatterns{
        {"glider", {0, 1, 0, 0, 0, 1, 1, 1, 1}},
        {"block", {1, 1, 1, 1}},
        {"blinker", {1, 1, 1}},
    };

    const auto it = legacyPatterns.find(patternId);
    if (it == legacyPatterns.end()) {
        return false;
    }

    cells = it->second;
    if (patternId == "glider") {
        width = 3;
        height = 3;
    }
    else if (patternId == "block") {
        width = 2;
        height = 2;
    }
    else if (patternId == "blinker") {
        width = 3;
        height = 1;
    }
    else {
        return false;
    }
    return true;
}

void normalizeStampInit(CaWorldInit& init)
{
    if (init.kind != "stamp") {
        return;
    }
}

bool initRecipesEqual(const CaWorldInit& a, const CaWorldInit& b)
{
    if (a.kind != b.kind) {
        return false;
    }

    if (a.kind == "randomRect") {
        return a.anchor == b.anchor && a.x == b.x && a.y == b.y && a.rectWidth == b.rectWidth
               && a.rectHeight == b.rectHeight && a.pctLive == b.pctLive && a.rngSeed == b.rngSeed
               && a.algoVersion == b.algoVersion;
    }

    if (a.kind == "symmetricRandom") {
        return a.symmetry == b.symmetry && a.pctLive == b.pctLive && a.rngSeed == b.rngSeed
               && a.anchor == b.anchor && a.extent == b.extent && a.algoVersion == b.algoVersion;
    }

    if (a.kind == "stamp") {
        return a.anchor == b.anchor && a.x == b.x && a.y == b.y && a.patW == b.patW && a.patH == b.patH
               && a.stampCells == b.stampCells;
    }

    if (a.kind == "liveBounds") {
        return a.lbX == b.lbX && a.lbY == b.lbY && a.lbWidth == b.lbWidth && a.lbHeight == b.lbHeight
               && a.cells == b.cells;
    }

    return false;
}

int defaultSymmetricStampSize(bool block44)
{
    return block44 ? 10 : 9;
}

void to_json(nlohmann::json& j, const CaWorldInit& init)
{
    j = nlohmann::json{
        {"name", init.name},
        {"kind", init.kind},
    };

    if (init.kind == "randomRect") {
        j["anchor"] = init.anchor;
        if (init.anchor == "absolute") {
            j["x"] = init.x;
            j["y"] = init.y;
        }
        j["width"] = init.rectWidth;
        j["height"] = init.rectHeight;
        j["pctLive"] = init.pctLive;
        j["rngSeed"] = init.rngSeed;
        j["algoVersion"] = init.algoVersion;
    }
    else if (init.kind == "symmetricRandom") {
        j["symmetry"] = init.symmetry;
        j["pctLive"] = init.pctLive;
        j["rngSeed"] = init.rngSeed;
        j["anchor"] = init.anchor;
        j["extent"] = init.extent;
        j["algoVersion"] = init.algoVersion;
    }
    else if (init.kind == "stamp") {
        j["anchor"] = init.anchor;
        j["patW"] = init.patW;
        j["patH"] = init.patH;
        j["cells"] = init.stampCells;
        if (init.anchor == "absolute") {
            j["anchorX"] = init.x;
            j["anchorY"] = init.y;
        }
    }
    else if (init.kind == "liveBounds") {
        j["x"] = init.lbX;
        j["y"] = init.lbY;
        j["width"] = init.lbWidth;
        j["height"] = init.lbHeight;
        j["cells"] = init.cells;
    }
}

void from_json(const nlohmann::json& j, CaWorldInit& init)
{
    init.name = j.value("name", std::string{});
    init.kind = j.value("kind", std::string{});
    init.anchor = j.value("anchor", std::string{"center"});
    init.x = j.value("x", 0);
    init.y = j.value("y", 0);
    init.rectWidth = j.value("width", 24);
    init.rectHeight = j.value("height", 24);
    init.pctLive = j.value("pctLive", 0.25);
    init.rngSeed = j.value("rngSeed", uint64_t{0});
    init.algoVersion = j.value("algoVersion", 1);
    init.symmetry = j.value("symmetry", std::string{});
    init.extent = j.value("extent", 9);

    init.patW = j.value("patW", 0);
    init.patH = j.value("patH", 0);
    init.stampCells.clear();
    if (j.contains("cells") && j["cells"].is_array() && init.kind == "stamp") {
        for (const auto& v : j["cells"]) {
            init.stampCells.push_back(static_cast<char>(v.get<int>()));
        }
    }

    if (init.kind == "stamp") {
        const std::string patternId = j.value("patternId", std::string{});
        if (!patternId.empty()
            && (init.stampCells.empty() || init.patW <= 0 || init.patH <= 0)) {
            int legacyW = 0;
            int legacyH = 0;
            std::vector<char> legacyCells;
            if (resolveLegacyPatternId(patternId, legacyW, legacyH, legacyCells)) {
                init.patW = legacyW;
                init.patH = legacyH;
                init.stampCells = std::move(legacyCells);
            }
        }
    }

    if (init.kind == "liveBounds") {
        init.lbX = j.value("x", 0);
        init.lbY = j.value("y", 0);
        init.lbWidth = j.value("width", 0);
        init.lbHeight = j.value("height", 0);
        init.cells.clear();
        if (j.contains("cells") && j["cells"].is_array()) {
            for (const auto& v : j["cells"]) {
                init.cells.push_back(static_cast<char>(v.get<int>()));
            }
        }
    }

    if (j.contains("anchorX")) {
        init.x = j["anchorX"].get<int>();
    }
    if (j.contains("anchorY")) {
        init.y = j["anchorY"].get<int>();
    }
}

CaWorldInit makeDefaultRandomRect(int gridW, int gridH, uint64_t rngSeed)
{
    CaWorldInit init;
    init.name = "center random";
    init.kind = "randomRect";
    init.anchor = "center";
    init.rectWidth = 24;
    init.rectHeight = 24;
    init.pctLive = 0.25;
    init.rngSeed = rngSeed;
    init.algoVersion = 1;
    (void)gridW;
    (void)gridH;
    return init;
}

CaWorldInit makeSmallRandomRect(int gridW, int gridH, uint64_t rngSeed)
{
    CaWorldInit init;
    init.name = "small random";
    init.kind = "randomRect";
    init.anchor = "center";
    init.rectWidth = 12;
    init.rectHeight = 12;
    init.pctLive = 0.25;
    init.rngSeed = rngSeed;
    init.algoVersion = 1;
    (void)gridW;
    (void)gridH;
    return init;
}

CaWorldInit makeSymmetricRandomInit(const std::string& symmetry,
                                    double pctLive,
                                    uint64_t rngSeed,
                                    int stampSize)
{
    CaWorldInit init;
    init.name = symmetry + " symmetric";
    init.kind = "symmetricRandom";
    init.symmetry = symmetry;
    init.anchor = "center";
    init.extent = stampSize;
    init.pctLive = pctLive;
    init.rngSeed = rngSeed;
    init.algoVersion = 1;
    return init;
}

CaWorldInit makeInlineStampInit(const std::string& name,
                                int width,
                                int height,
                                std::vector<char> cells,
                                const std::string& anchor)
{
    CaWorldInit init;
    init.name = name;
    init.kind = "stamp";
    init.anchor = anchor;
    init.patW = width;
    init.patH = height;
    init.stampCells = std::move(cells);
    return init;
}

void applyWorldInit(Grid<char>& grid, const CaWorldInit& init)
{
    grid.setAll(0);

    if (init.kind == "randomRect") {
        int anchorX = 0;
        int anchorY = 0;
        resolveAnchor(init, grid.width(), grid.height(), anchorX, anchorY);
        const int startX = anchorX - init.rectWidth / 2;
        const int startY = anchorY - init.rectHeight / 2;
        CaSeededRng rng{init.rngSeed};
        fillRandomRect(grid, startX, startY, init.rectWidth, init.rectHeight, init.pctLive, rng);
        return;
    }

    if (init.kind == "symmetricRandom") {
        const int stampSize = resolveSymmetricStampSize(init.extent);
        Grid<char> stamp{stampSize, stampSize, 0};
        CaSeededRng rng{init.rngSeed};
        const bool evenStamp = (stampSize % 2) == 0;
        if (init.symmetry == "c4") {
            if (evenStamp) {
                applySymmetricC4Even(stamp, init.pctLive, rng);
            }
            else {
                const int cx = stampSize / 2;
                const int cy = stampSize / 2;
                applySymmetricC4Odd(stamp, cx, cy, init.pctLive, rng);
            }
        }
        else {
            if (evenStamp) {
                applySymmetricD4Even(stamp, init.pctLive, rng);
            }
            else {
                const int cx = stampSize / 2;
                const int cy = stampSize / 2;
                applySymmetricD4Odd(stamp, cx, cy, init.pctLive, rng);
            }
        }

        int anchorX = 0;
        int anchorY = 0;
        resolveAnchor(init, grid.width(), grid.height(), anchorX, anchorY);
        blitStampGrid(grid, anchorX, anchorY, stamp);
        return;
    }

    if (init.kind == "stamp") {
        if (init.patW <= 0 || init.patH <= 0
            || static_cast<int>(init.stampCells.size()) != init.patW * init.patH) {
            return;
        }

        int anchorX = 0;
        int anchorY = 0;
        resolveAnchor(init, grid.width(), grid.height(), anchorX, anchorY);
        if (init.anchor == "absolute") {
            anchorX = init.x;
            anchorY = init.y;
        }
        blitPattern(grid, anchorX, anchorY, init.patW, init.patH, init.stampCells);
        return;
    }

    if (init.kind == "liveBounds") {
        blitLiveBounds(grid, init);
    }
}

bool computeLiveBounds(const Grid<char>& grid, CaWorldInit& out)
{
    const int gridW = grid.width();
    const int gridH = grid.height();

    int minX = gridW;
    int minY = gridH;
    int maxX = -1;
    int maxY = -1;

    for (int y = 0; y < gridH; ++y) {
        for (int x = 0; x < gridW; ++x) {
            if (grid.get(x, y)) {
                minX = std::min(minX, x);
                minY = std::min(minY, y);
                maxX = std::max(maxX, x);
                maxY = std::max(maxY, y);
            }
        }
    }

    if (maxX < 0) {
        return false;
    }

    const int bboxW = maxX - minX + 1;
    const int bboxH = maxY - minY + 1;

    out = CaWorldInit{};
    out.name = "live bounds";
    out.kind = "liveBounds";
    out.lbX = minX;
    out.lbY = minY;
    out.lbWidth = bboxW;
    out.lbHeight = bboxH;
    out.cells.assign(static_cast<size_t>(bboxW * bboxH), 0);

    for (int y = 0; y < bboxH; ++y) {
        for (int x = 0; x < bboxW; ++x) {
            out.cells[static_cast<size_t>(y * bboxW + x)] = grid.get(minX + x, minY + y);
        }
    }

    return true;
}

CaWorldInit liveBoundsFromFullGrid(int gridW, int gridH, const std::vector<char>& cells)
{
    Grid<char> grid{gridW, gridH, 0};
    if (static_cast<int>(cells.size()) == gridW * gridH) {
        grid.cells() = cells;
    }

    CaWorldInit out;
    if (!computeLiveBounds(grid, out)) {
        out.kind = "liveBounds";
        out.name = "empty";
        out.lbX = 0;
        out.lbY = 0;
        out.lbWidth = 0;
        out.lbHeight = 0;
    }
    return out;
}
