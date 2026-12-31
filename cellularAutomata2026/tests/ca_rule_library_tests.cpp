#include "Block44RuleLibrary.h"

#include "Block44Simulation.h"

#include "CaRuleLibrary.h"

#include "CaSavePaths.h"

#include "CaSimulationController.h"

#include "CaWorldInit.h"

#include "LifeRuleLibrary.h"

#include "LifeRuleTable.h"

#include "LifeSimulation.h"



#include <algorithm>

#include <cstdlib>

#include <filesystem>

#include <fstream>

#include <gtest/gtest.h>

#include <vector>



namespace fs = std::filesystem;



namespace {



void setSaveRootEnv(const std::string& path)

{

#ifdef _WIN32

    _putenv_s("CA2026_SAVE_ROOT", path.c_str());

#else

    setenv("CA2026_SAVE_ROOT", path.c_str(), 1);

#endif

}



class TempSaveRoot

{

    fs::path root;



public:

    TempSaveRoot()

    {

        root = fs::temp_directory_path() / "ca2026_rule_tests";

        fs::remove_all(root);

        fs::create_directories(root);

        setSaveRootEnv(root.string());

    }



    ~TempSaveRoot()

    {

        setSaveRootEnv("");

        fs::remove_all(root);

    }



    fs::path lifeLibraryPath() const { return root / "life3" / "library.json"; }

    fs::path block44LibraryPath() const { return root / "block44" / "library.json"; }

};



CaWorldInit namedInit(const std::string& name)

{

    CaWorldInit init;

    init.name = name;

    init.kind = "randomRect";

    init.anchor = "center";

    init.rectWidth = 8;

    init.rectHeight = 8;

    init.pctLive = 0.5;

    init.rngSeed = 1234;

    init.algoVersion = 1;

    return init;

}



CaWorldInit gliderStampInit(const std::string& name = "glider")

{

    return makeInlineStampInit(name, 3, 3, {0, 1, 0, 0, 0, 1, 1, 1, 1});

}



CaWorldInit blockStampInit(const std::string& name = "block")

{

    return makeInlineStampInit(name, 2, 2, {1, 1, 1, 1});

}



std::vector<char> captureGrid(const Grid<char>& grid)

{

    return grid.cells();

}



} // namespace



TEST(LifeRuleLibrary, RoundTripConwayRuleAndInitRecipe)

{

    TempSaveRoot temp;

    LifeRuleLibrary library;



    LifeSimulation sim(15, 15, std::make_shared<ConwayRuleSet>());

    CaWorldInit init = gliderStampInit("glider seed");

    sim.applyWorldInit(init);



    ASSERT_TRUE(library.saveCurrentFromSimulation(sim, init, true));

    fs::create_directories(temp.lifeLibraryPath().parent_path());

    ASSERT_TRUE(library.saveToFile(temp.lifeLibraryPath().string()));



    LifeRuleLibrary loaded;

    ASSERT_TRUE(loaded.loadFromFile(temp.lifeLibraryPath().string()));

    ASSERT_EQ(loaded.entryCount(), 1);

    EXPECT_EQ(loaded.entryAt(0).note, "glider seed");

    EXPECT_EQ(loaded.entryAt(0).rule.size(), 512u);

    EXPECT_EQ(loaded.entryAt(0).inits.size(), 1u);

    EXPECT_EQ(loaded.entryAt(0).inits.front().kind, "stamp");

    EXPECT_EQ(loaded.entryAt(0).inits.front().patW, 3);

    EXPECT_EQ(loaded.entryAt(0).inits.front().patH, 3);

    EXPECT_EQ(loaded.entryAt(0).inits.front().stampCells.size(), 9u);

    EXPECT_EQ(loaded.entryAt(0).world.width, 15);

    EXPECT_EQ(loaded.entryAt(0).world.height, 15);



    LifeSimulation restored(8, 8, std::make_shared<ConwayRuleSet>());

    ASSERT_TRUE(loaded.applyCurrentToSimulation(restored));

    EXPECT_EQ(restored.width(), 15);

    EXPECT_EQ(restored.get(7, 6), 1);

    EXPECT_EQ(restored.get(8, 7), 1);

}



TEST(Block44RuleLibrary, RoundTripSymRule)

{

    TempSaveRoot temp;

    Block44RuleLibrary library;



    Block44Simulation sim(32, 32);

    sim.randomizeRules();

    std::vector<uint32_t> before;

    sim.captureSymRule(before);



    CaWorldInit init = namedInit("block rule");

    ASSERT_TRUE(library.saveCurrentFromSimulation(sim, init, true));

    fs::create_directories(temp.block44LibraryPath().parent_path());

    ASSERT_TRUE(library.saveToFile(temp.block44LibraryPath().string()));



    Block44RuleLibrary loaded;

    ASSERT_TRUE(loaded.loadFromFile(temp.block44LibraryPath().string()));

    ASSERT_EQ(loaded.entryCount(), 1);

    EXPECT_EQ(loaded.entryAt(0).symRule, before);

    EXPECT_EQ(loaded.entryAt(0).world.width, 32);



    Block44Simulation restored(16, 16);

    ASSERT_TRUE(loaded.applyCurrentToSimulation(restored));

    EXPECT_EQ(restored.width(), 32);

    std::vector<uint32_t> after;

    restored.captureSymRule(after);

    EXPECT_EQ(after, before);

}



TEST(CaRuleLibrary, RejectsWrongEngineJson)

{

    TempSaveRoot temp;

    fs::create_directories(temp.lifeLibraryPath().parent_path());

    {

        std::ofstream out(temp.lifeLibraryPath());

        out << R"({"engine":"block44","formatVersion":2,"entries":[]})";

    }



    LifeRuleLibrary life;

    EXPECT_FALSE(life.loadFromFile(temp.lifeLibraryPath().string()));

}



TEST(CaRuleLibrary, NextPrevWrapsEntries)

{

    TempSaveRoot temp;

    CaRuleLibrary library;



    LifeSimulation sim(16, 16, std::make_shared<ConwayRuleSet>());

    library.life().saveCurrentFromSimulation(sim, namedInit("a"), true);

    sim.randomizeRules();

    library.life().saveCurrentFromSimulation(sim, namedInit("b"), true);

    fs::create_directories(temp.lifeLibraryPath().parent_path());

    ASSERT_TRUE(library.saveForFlavor(SimulationFlavor::Life3));



    library.loadForFlavor(SimulationFlavor::Life3);

    ASSERT_EQ(library.entryCount(SimulationFlavor::Life3), 2);

    EXPECT_EQ(library.currentRuleIndex(SimulationFlavor::Life3), 1);



    ASSERT_TRUE(library.nextRule(SimulationFlavor::Life3));

    EXPECT_EQ(library.currentRuleIndex(SimulationFlavor::Life3), 0);



    ASSERT_TRUE(library.prevRule(SimulationFlavor::Life3));

    EXPECT_EQ(library.currentRuleIndex(SimulationFlavor::Life3), 1);

}



TEST(LifeRuleLibrary, AppendSecondInitToSameRule)

{

    LifeRuleLibrary library;

    LifeSimulation sim(16, 16, std::make_shared<ConwayRuleSet>());



    CaWorldInit initA = namedInit("a");

    ASSERT_TRUE(library.saveCurrentFromSimulation(sim, initA, true));



    CaWorldInit initB = namedInit("b");

    initB.rngSeed = 5678;

    ASSERT_TRUE(library.saveCurrentFromSimulation(sim, initB, true));



    ASSERT_EQ(library.entryCount(), 1);

    EXPECT_EQ(library.entryAt(0).inits.size(), 2u);

    EXPECT_EQ(library.initIndex(), 1);

}



TEST(LifeRuleLibrary, DuplicateSaveIsNoOp)

{

    LifeRuleLibrary library;

    LifeSimulation sim(16, 16, std::make_shared<ConwayRuleSet>());



    CaWorldInit init = namedInit("a");

    ASSERT_TRUE(library.saveCurrentFromSimulation(sim, init, true));

    ASSERT_TRUE(library.saveCurrentFromSimulation(sim, init, true));



    ASSERT_EQ(library.entryCount(), 1);

    EXPECT_EQ(library.entryAt(0).inits.size(), 1u);

}



TEST(LifeRuleLibrary, RuleChangeCreatesNewEntry)

{

    LifeRuleLibrary library;

    LifeSimulation sim(16, 16, std::make_shared<ConwayRuleSet>());



    CaWorldInit init = namedInit("a");

    ASSERT_TRUE(library.saveCurrentFromSimulation(sim, init, true));

    sim.randomizeRules();

    ASSERT_TRUE(library.saveCurrentFromSimulation(sim, init, true));



    ASSERT_EQ(library.entryCount(), 2);

    EXPECT_EQ(library.currentRuleIndex(), 1);

    EXPECT_EQ(library.entryAt(0).inits.size(), 1u);

    EXPECT_EQ(library.entryAt(1).inits.size(), 1u);

}



TEST(CaRuleLibrary, EntryMetadataAndInitLabels)

{

    CaRuleLibrary library;

    LifeSimulation sim(16, 16, std::make_shared<ConwayRuleSet>());



    CaWorldInit initA = namedInit("alpha");

    ASSERT_TRUE(library.life().saveCurrentFromSimulation(sim, initA, true));



    CaWorldInit initB = namedInit("beta");

    initB.rngSeed = 4242;

    ASSERT_TRUE(library.life().saveCurrentFromSimulation(sim, initB, true));



    EXPECT_EQ(library.entryNote(SimulationFlavor::Life3, 0), "alpha");

    EXPECT_EQ(library.initCountForEntry(SimulationFlavor::Life3, 0), 2);

    EXPECT_EQ(library.initLabel(SimulationFlavor::Life3, 0, 0), "alpha (randomRect)");

    EXPECT_EQ(library.initLabel(SimulationFlavor::Life3, 0, 1), "beta (randomRect)");

}



TEST(CaSimulationController, SelectSavedRuleAtByIndex)

{

    CaSimulationController controller;

    controller.setFlavor(SimulationFlavor::Life3);



    LifeSimulation* life = dynamic_cast<LifeSimulation*>(controller.sim());

    ASSERT_NE(life, nullptr);



    // The library already has the rules from the saves folder, and shows one of them.
    // A new rule makes sure that saving adds an entry.
    const int alreadySaved = controller.savedRuleCount();

    life->randomizeRulesForBand(2, true);

    CaWorldInit init = namedInit("first");

    ASSERT_TRUE(controller.rules().life().saveCurrentFromSimulation(*life, init, true));

    life->randomizeRulesForBand(2, true);

    ASSERT_TRUE(controller.rules().life().saveCurrentFromSimulation(*life, init, true));



    ASSERT_EQ(controller.savedRuleCount(), alreadySaved + 2);

    EXPECT_EQ(controller.savedRuleIndex(), alreadySaved + 1);



    ASSERT_TRUE(controller.selectSavedRuleAt(0));

    EXPECT_EQ(controller.savedRuleIndex(), 0);

}



TEST(CaSavePaths, UsesCompileTimeRootByDefault)

{

#ifdef CA2026_SAVE_ROOT

    EXPECT_FALSE(CaSavePaths::saveRoot().empty());

#endif

}



TEST(CaWorldInit, RandomRectDeterministic)

{

    Grid<char> a{32, 32, 0};

    Grid<char> b{32, 32, 0};



    CaWorldInit init = makeDefaultRandomRect(32, 32, 4242);

    applyWorldInit(a, init);

    applyWorldInit(b, init);



    EXPECT_EQ(captureGrid(a), captureGrid(b));

}



TEST(CaWorldInit, SymmetricD4AndC4Deterministic)

{

    Grid<char> d4a{32, 32, 0};

    Grid<char> d4b{32, 32, 0};

    Grid<char> c4a{32, 32, 0};

    Grid<char> c4b{32, 32, 0};



    CaWorldInit d4 = makeSymmetricRandomInit("d4", 0.35, 9001, 9);

    CaWorldInit c4 = makeSymmetricRandomInit("c4", 0.35, 9001, 9);



    applyWorldInit(d4a, d4);

    applyWorldInit(d4b, d4);

    applyWorldInit(c4a, c4);

    applyWorldInit(c4b, c4);



    EXPECT_EQ(captureGrid(d4a), captureGrid(d4b));

    EXPECT_EQ(captureGrid(c4a), captureGrid(c4b));

    EXPECT_NE(captureGrid(d4a), captureGrid(c4a));

}



TEST(CaWorldInit, SymmetricStampFootprintIsSmall)

{

    Grid<char> grid{127, 127, 0};

    CaWorldInit d4 = makeSymmetricRandomInit("d4", 0.35, 9001, 9);

    applyWorldInit(grid, d4);



    int liveCount = 0;

    int minX = 127;

    int minY = 127;

    int maxX = -1;

    int maxY = -1;

    for (int y = 0; y < 127; ++y) {

        for (int x = 0; x < 127; ++x) {

            if (grid.get(x, y)) {

                ++liveCount;

                minX = std::min(minX, x);

                minY = std::min(minY, y);

                maxX = std::max(maxX, x);

                maxY = std::max(maxY, y);

            }

        }

    }



    EXPECT_GT(liveCount, 0);

    EXPECT_LE(liveCount, 81);

    EXPECT_LE(maxX - minX + 1, 9);

    EXPECT_LE(maxY - minY + 1, 9);



    Grid<char> blockGrid{128, 128, 0};

    CaWorldInit blockD4 = makeSymmetricRandomInit("d4", 0.35, 9001, 10);

    applyWorldInit(blockGrid, blockD4);



    liveCount = 0;

    minX = 128;

    minY = 128;

    maxX = -1;

    maxY = -1;

    for (int y = 0; y < 128; ++y) {

        for (int x = 0; x < 128; ++x) {

            if (blockGrid.get(x, y)) {

                ++liveCount;

                minX = std::min(minX, x);

                minY = std::min(minY, y);

                maxX = std::max(maxX, x);

                maxY = std::max(maxY, y);

            }

        }

    }



    EXPECT_GT(liveCount, 0);

    EXPECT_LE(liveCount, 100);

    EXPECT_LE(maxX - minX + 1, 10);

    EXPECT_LE(maxY - minY + 1, 10);



    Grid<char> blockFull{128, 128, 0};

    applyWorldInit(blockFull, makeSymmetricRandomInit("d4", 1.0, 42, 10));

    EXPECT_EQ(blockFull.get(59, 59), 1);

    EXPECT_EQ(blockFull.get(68, 59), 1);

    EXPECT_EQ(blockFull.get(59, 68), 1);

    EXPECT_EQ(blockFull.get(68, 68), 1);

}



TEST(CaWorldInit, SymmetricStampFillsCornersAtFullDensity)

{

    Grid<char> world{127, 127, 0};

    applyWorldInit(world, makeSymmetricRandomInit("d4", 1.0, 42, 9));

    EXPECT_EQ(world.get(59, 59), 1);

    EXPECT_EQ(world.get(67, 59), 1);

    EXPECT_EQ(world.get(59, 67), 1);

    EXPECT_EQ(world.get(67, 67), 1);



    Grid<char> c4World{127, 127, 0};

    applyWorldInit(c4World, makeSymmetricRandomInit("c4", 1.0, 42, 9));

    EXPECT_EQ(c4World.get(59, 59), 1);

    EXPECT_EQ(c4World.get(67, 59), 1);

    EXPECT_EQ(c4World.get(59, 67), 1);

    EXPECT_EQ(c4World.get(67, 67), 1);



    Grid<char> blockWorld{128, 128, 0};

    applyWorldInit(blockWorld, makeSymmetricRandomInit("d4", 1.0, 42, 10));

    EXPECT_EQ(blockWorld.get(59, 59), 1);

    EXPECT_EQ(blockWorld.get(68, 59), 1);

    EXPECT_EQ(blockWorld.get(59, 68), 1);

    EXPECT_EQ(blockWorld.get(68, 68), 1);

}



TEST(CaWorldInit, EvenSymmetricStampUsesBetweenCellCenter)

{

    Grid<char> stamp{10, 10, 0};

    applyWorldInit(stamp, makeSymmetricRandomInit("d4", 0.5, 7777, 10));



    const auto mx = [](int v) { return 9 - v; };

    for (int y = 0; y < 10; ++y) {

        for (int x = 0; x < 10; ++x) {

            const char value = stamp.get(x, y);

            EXPECT_EQ(stamp.get(mx(x), y), value);

            EXPECT_EQ(stamp.get(x, mx(y)), value);

            EXPECT_EQ(stamp.get(mx(x), mx(y)), value);

            EXPECT_EQ(stamp.get(y, x), value);

            EXPECT_EQ(stamp.get(mx(y), x), value);

            EXPECT_EQ(stamp.get(y, mx(x)), value);

            EXPECT_EQ(stamp.get(mx(y), mx(x)), value);

        }

    }



    EXPECT_EQ(stamp.get(4, 4), stamp.get(5, 5));

    EXPECT_EQ(stamp.get(4, 5), stamp.get(5, 4));

}



TEST(CaWorldInit, LiveBoundsRoundTrip)

{

    LifeSimulation sim(16, 16, std::make_shared<ConwayRuleSet>());

    sim.set(4, 4, 1);

    sim.set(5, 4, 1);

    sim.set(4, 5, 1);

    sim.set(5, 5, 1);



    CaWorldInit bounds;

    ASSERT_TRUE(computeLiveBounds(sim.grid(), bounds));

    EXPECT_EQ(bounds.lbX, 4);

    EXPECT_EQ(bounds.lbY, 4);

    EXPECT_EQ(bounds.lbWidth, 2);

    EXPECT_EQ(bounds.lbHeight, 2);



    LifeSimulation restored(16, 16, std::make_shared<ConwayRuleSet>());

    restored.applyWorldInit(bounds);

    EXPECT_EQ(restored.get(4, 4), 1);

    EXPECT_EQ(restored.get(5, 5), 1);

    EXPECT_EQ(restored.get(0, 0), 0);

}



TEST(CaWorldInit, V1SeedMigratesToLiveBounds)

{

    TempSaveRoot temp;

    fs::create_directories(temp.lifeLibraryPath().parent_path());



    std::vector<char> cells(16 * 16, 0);

    cells[5 * 16 + 5] = 1;

    cells[5 * 16 + 6] = 1;

    cells[6 * 16 + 5] = 1;

    cells[6 * 16 + 6] = 1;



    nlohmann::json doc;

    doc["engine"] = "life3";

    doc["formatVersion"] = 1;

    doc["entries"] = nlohmann::json::array();

    nlohmann::json entry;

    entry["note"] = "legacy";

    entry["rule"] = std::vector<int>(512, 0);

    entry["rule"][9] = 1;

    entry["seeds"] = nlohmann::json::array();

    entry["seeds"].push_back({

        {"name", "full"},

        {"width", 16},

        {"height", 16},

        {"cells", cells},

    });

    doc["entries"].push_back(entry);



    {

        std::ofstream out(temp.lifeLibraryPath());

        out << doc.dump(2);

    }



    LifeRuleLibrary library;

    ASSERT_TRUE(library.loadFromFile(temp.lifeLibraryPath().string()));

    ASSERT_EQ(library.entryCount(), 1);

    ASSERT_EQ(library.entryAt(0).inits.size(), 1u);

    EXPECT_EQ(library.entryAt(0).inits.front().kind, "liveBounds");

    EXPECT_EQ(library.entryAt(0).inits.front().lbWidth, 2);

    EXPECT_EQ(library.entryAt(0).inits.front().lbHeight, 2);

}



TEST(CaWorldInit, InlineStampGlider)

{

    LifeSimulation sim(16, 16, std::make_shared<ConwayRuleSet>());

    CaWorldInit init = gliderStampInit();

    sim.applyWorldInit(init);



    EXPECT_EQ(sim.get(8, 7), 1);

    EXPECT_EQ(sim.get(9, 8), 1);

    EXPECT_EQ(sim.get(7, 9), 1);

    EXPECT_EQ(sim.get(8, 9), 1);

    EXPECT_EQ(sim.get(9, 9), 1);

}



TEST(LifeRuleLibrary, MultipleInitsApplyFirst)
{
    TempSaveRoot temp;
    fs::create_directories(temp.lifeLibraryPath().parent_path());

    nlohmann::json doc;
    doc["engine"] = "life3";
    doc["formatVersion"] = 2;
    doc["entries"] = nlohmann::json::array();

    nlohmann::json entry;
    entry["note"] = "multi";
    entry["rule"] = std::vector<int>(512, 0);
    entry["rule"][9] = 1;
    entry["world"] = {{"width", 15}, {"height", 15}, {"toroidal", true}};

    CaWorldInit randomInit = makeDefaultRandomRect(15, 15, 1);
    randomInit.rectWidth = 4;
    randomInit.rectHeight = 4;
    randomInit.pctLive = 1.0;

    CaWorldInit stampInit = blockStampInit();

    entry["inits"] = nlohmann::json::array({randomInit, stampInit});
    doc["entries"].push_back(entry);

    {
        std::ofstream out(temp.lifeLibraryPath());
        out << doc.dump(2);
    }

    LifeRuleLibrary library;
    ASSERT_TRUE(library.loadFromFile(temp.lifeLibraryPath().string()));

    LifeSimulation sim(15, 15, std::make_shared<ConwayRuleSet>());
    ASSERT_TRUE(library.applyCurrentToSimulation(sim));

    Grid<char> expected{15, 15, 0};
    applyWorldInit(expected, randomInit);
    EXPECT_EQ(sim.grid().cells(), expected.cells());

    ASSERT_TRUE(library.nextInit(sim));

    Grid<char> blockExpected{15, 15, 0};
    applyWorldInit(blockExpected, stampInit);
    EXPECT_EQ(sim.grid().cells(), blockExpected.cells());
    EXPECT_EQ(library.initIndex(), 1);

    ASSERT_TRUE(library.prevInit(sim));
    EXPECT_EQ(sim.grid().cells(), expected.cells());
}



TEST(LifeRuleLibrary, LegacyPatternIdMigratesOnLoad)
{
    TempSaveRoot temp;
    fs::create_directories(temp.lifeLibraryPath().parent_path());

    nlohmann::json doc;
    doc["engine"] = "life3";
    doc["formatVersion"] = 2;
    doc["entries"] = nlohmann::json::array();

    nlohmann::json entry;
    entry["note"] = "legacy glider id";
    entry["rule"] = std::vector<int>(512, 0);
    entry["rule"][9] = 1;
    entry["world"] = {{"width", 15}, {"height", 15}, {"toroidal", true}};
    entry["inits"] = nlohmann::json::array({
        nlohmann::json{
            {"name", "glider"},
            {"kind", "stamp"},
            {"patternId", "glider"},
            {"anchor", "center"},
        },
    });
    doc["entries"].push_back(entry);

    {
        std::ofstream out(temp.lifeLibraryPath());
        out << doc.dump(2);
    }

    LifeRuleLibrary library;
    ASSERT_TRUE(library.loadFromFile(temp.lifeLibraryPath().string()));
    ASSERT_EQ(library.entryAt(0).inits.front().patW, 3);
    ASSERT_EQ(library.entryAt(0).inits.front().patH, 3);
    ASSERT_EQ(library.entryAt(0).inits.front().stampCells.size(), 9u);

    LifeSimulation sim(15, 15, std::make_shared<ConwayRuleSet>());
    ASSERT_TRUE(library.applyCurrentToSimulation(sim));
    EXPECT_EQ(sim.get(7, 6), 1);
    EXPECT_EQ(sim.get(8, 7), 1);
}


