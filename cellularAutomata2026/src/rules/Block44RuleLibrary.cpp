#include "Block44RuleLibrary.h"



#include "Block44Simulation.h"
#include "CaGridDefaults.h"
#include "CaRuleSeed.h"



#include <algorithm>
#include <fstream>



namespace {

CaWorldInit buildInitToSave(Block44Simulation& sim, const CaWorldInit& initRecipe, bool initFromProvenance)
{
    if (initFromProvenance) {
        CaWorldInit init = initRecipe;
        normalizeStampInit(init);
        return init;
    }

    CaWorldInit bounds;
    if (computeLiveBounds(sim.grid(), bounds)) {
        return bounds;
    }

    CaWorldInit fallback = makeDefaultRandomRect(sim.width(), sim.height(), 0);
    fallback.rectWidth = 20;
    fallback.rectHeight = 20;
    fallback.pctLive = 0.20;
    return fallback;
}

bool block44RulesMatch(const Block44RuleEntry& entry, Block44Simulation& sim)
{
    std::vector<uint32_t> current;
    sim.captureSymRule(current);
    return entry.symRule == current;
}

} // namespace



const Block44RuleEntry& Block44RuleLibrary::entryAt(int index) const

{

    return entries.at(static_cast<size_t>(index));

}



Block44RuleEntry& Block44RuleLibrary::entryAt(int index)

{

    return entries.at(static_cast<size_t>(index));

}



namespace {



bool readBlock44EntryV2(const nlohmann::json& item, Block44RuleEntry& entry, int expectedSymRuleSize)

{

    entry.note = item.value("note", std::string{});

    entry.rating = item.value("rating", 0);

    entry.symRule.clear();

    entry.inits.clear();



    if (!item.contains("symRule") || !item["symRule"].is_array()) {

        return false;

    }



    for (const auto& v : item["symRule"]) {

        entry.symRule.push_back(static_cast<uint32_t>(v.get<int>()));

    }



    if (expectedSymRuleSize >= 0 && static_cast<int>(entry.symRule.size()) != expectedSymRuleSize) {

        return false;

    }



    if (item.contains("world") && item["world"].is_object()) {

        from_json(item["world"], entry.world);

        entry.world.width = evenDimension(entry.world.width);

        entry.world.height = evenDimension(entry.world.height);

    }



    if (item.contains("inits") && item["inits"].is_array()) {

        for (const auto& initJson : item["inits"]) {

            CaWorldInit init;

            from_json(initJson, init);

            entry.inits.push_back(std::move(init));

        }

    }



    return !entry.symRule.empty();

}



bool readBlock44EntryV1(const nlohmann::json& item,

                        Block44RuleEntry& entry,

                        int expectedSymRuleSize,

                        int fallbackGridW,

                        int fallbackGridH)

{

    entry.note = item.value("note", std::string{});

    entry.rating = item.value("rating", 0);

    entry.symRule.clear();

    entry.inits.clear();

    entry.world = CaWorldEnvelope{};

    entry.world.width = fallbackGridW;

    entry.world.height = fallbackGridH;

    entry.world.toroidal = true;



    if (!item.contains("symRule") || !item["symRule"].is_array()) {

        return false;

    }



    for (const auto& v : item["symRule"]) {

        entry.symRule.push_back(static_cast<uint32_t>(v.get<int>()));

    }



    if (expectedSymRuleSize >= 0 && static_cast<int>(entry.symRule.size()) != expectedSymRuleSize) {

        return false;

    }



    if (item.contains("seeds") && item["seeds"].is_array()) {

        for (const auto& seedJson : item["seeds"]) {

            CaRuleSeed seed;

            from_json(seedJson, seed);

            if (seed.width > 0 && seed.height > 0 && !seed.cells.empty()) {

                entry.world.width = evenDimension(seed.width);

                entry.world.height = evenDimension(seed.height);

                entry.inits.push_back(liveBoundsFromFullGrid(seed.width, seed.height, seed.cells));

            }

        }

    }



    return !entry.symRule.empty();

}



void writeBlock44Entry(nlohmann::json& item, Block44RuleEntry entry)
{
    for (CaWorldInit& init : entry.inits) {
        normalizeStampInit(init);
    }

    item["note"] = entry.note;
    item["rating"] = entry.rating;
    item["symRule"] = entry.symRule;
    item["world"] = entry.world;
    if (!entry.inits.empty()) {
        item["inits"] = entry.inits;
    }
}

bool applyInitAtIndex(Block44Simulation& sim, const std::vector<CaWorldInit>& inits, int initIndex)
{
    if (inits.empty()) {
        return false;
    }

    const int clamped = std::max(0, std::min(initIndex, static_cast<int>(inits.size()) - 1));
    sim.applyWorldInit(inits[static_cast<size_t>(clamped)]);
    return true;
}



} // namespace



bool Block44RuleLibrary::loadFromFile(const std::string& path)

{

    std::ifstream in(path);

    if (!in) {

        entries.clear();

        currentIndex = -1;

        return false;

    }



    nlohmann::json doc;

    try {

        in >> doc;

    }

    catch (const nlohmann::json::exception&) {

        return false;

    }



    if (!doc.is_object()) {

        return false;

    }



    if (doc.contains("engine") && doc["engine"].is_string()) {

        if (doc["engine"].get<std::string>() != "block44") {

            return false;

        }

    }



    const int formatVersion = doc.value("formatVersion", 1);

    const int expectedSymRuleSize = Block44Simulation::expectedSymRuleSize();



    if (!doc.contains("entries") || !doc["entries"].is_array()) {

        entries.clear();

        currentIndex = -1;

        return true;

    }



    std::vector<Block44RuleEntry> loaded;

    for (const auto& item : doc["entries"]) {

        Block44RuleEntry entry;

        const bool ok = formatVersion >= 2

            ? readBlock44EntryV2(item, entry, expectedSymRuleSize)

            : readBlock44EntryV1(item, entry, expectedSymRuleSize, kDefaultBlock44GridSize, kDefaultBlock44GridSize);

        if (ok) {

            loaded.push_back(std::move(entry));

        }

    }



    entries = std::move(loaded);

    currentInitIndex = 0;

    if (entries.empty()) {

        currentIndex = -1;

    }

    else if (currentIndex < 0 || currentIndex >= entryCount()) {

        currentIndex = 0;

    }



    return true;

}



bool Block44RuleLibrary::saveToFile(const std::string& path) const

{

    nlohmann::json doc;

    doc["engine"] = "block44";

    doc["formatVersion"] = kFormatVersion;

    doc["entries"] = nlohmann::json::array();



    for (const auto& entry : entries) {

        nlohmann::json item;

        writeBlock44Entry(item, entry);

        doc["entries"].push_back(std::move(item));

    }



    std::ofstream out(path);

    if (!out) {

        return false;

    }



    out << doc.dump(2);

    return out.good();

}



bool Block44RuleLibrary::selectIndex(int index)

{

    if (index < 0 || index >= entryCount()) {

        return false;

    }

    currentIndex = index;

    currentInitIndex = 0;

    return true;

}



bool Block44RuleLibrary::nextIndex()

{

    if (entryCount() == 0) {

        return false;

    }

    currentIndex = (currentIndex + 1) % entryCount();

    currentInitIndex = 0;

    return true;

}



bool Block44RuleLibrary::prevIndex()

{

    if (entryCount() == 0) {

        return false;

    }

    currentIndex = (currentIndex - 1 + entryCount()) % entryCount();

    currentInitIndex = 0;

    return true;

}



bool Block44RuleLibrary::saveCurrentFromSimulation(Block44Simulation& sim,

                                                     const CaWorldInit& initRecipe,

                                                     bool initFromProvenance)

{

    CaWorldInit initToSave = buildInitToSave(sim, initRecipe, initFromProvenance);



    if (currentIndex >= 0 && currentIndex < entryCount()) {

        Block44RuleEntry& entry = entryAt(currentIndex);

        if (block44RulesMatch(entry, sim)) {

            for (const CaWorldInit& existing : entry.inits) {

                if (initRecipesEqual(initToSave, existing)) {

                    return true;

                }

            }



            entry.inits.push_back(std::move(initToSave));

            currentInitIndex = static_cast<int>(entry.inits.size()) - 1;

            entry.world.width = evenDimension(sim.width());

            entry.world.height = evenDimension(sim.height());

            entry.world.toroidal = sim.isToroidal();

            return true;

        }

    }



    Block44RuleEntry entry;

    entry.note = initRecipe.name.empty() ? "saved rule" : initRecipe.name;

    entry.rating = 0;

    sim.captureSymRule(entry.symRule);

    entry.world.width = evenDimension(sim.width());

    entry.world.height = evenDimension(sim.height());

    entry.world.toroidal = sim.isToroidal();

    entry.inits.push_back(std::move(initToSave));



    entries.push_back(std::move(entry));

    currentIndex = entryCount() - 1;

    currentInitIndex = 0;



    return true;

}



bool Block44RuleLibrary::applyIndexToSimulation(int index, Block44Simulation& sim)

{

    if (!selectIndex(index)) {

        return false;

    }

    return applyCurrentToSimulation(sim);

}



bool Block44RuleLibrary::applyCurrentToSimulation(Block44Simulation& sim) const

{

    if (currentIndex < 0 || currentIndex >= entryCount()) {

        return false;

    }



    const Block44RuleEntry& entry = entryAt(currentIndex);



    if (entry.world.width > 0 && entry.world.height > 0) {

        const int w = evenDimension(entry.world.width, sim.width());

        const int h = evenDimension(entry.world.height, sim.height());

        if (sim.width() != w || sim.height() != h) {

            sim.resizeGrid(w, h);

        }

        sim.setToroidal(entry.world.toroidal);

    }



    if (!sim.applySymRule(entry.symRule)) {

        return false;

    }



    if (applyInitAtIndex(sim, entry.inits, currentInitIndex)) {
        return true;
    }

    sim.randomizeWorld();

    return true;
}

int Block44RuleLibrary::initCountForCurrentEntry() const
{
    if (currentIndex < 0 || currentIndex >= entryCount()) {
        return 0;
    }
    return static_cast<int>(entryAt(currentIndex).inits.size());
}

bool Block44RuleLibrary::applyInitToSimulation(Block44Simulation& sim, int initIndex) const
{
    if (currentIndex < 0 || currentIndex >= entryCount()) {
        return false;
    }
    return applyInitAtIndex(sim, entryAt(currentIndex).inits, initIndex);
}

bool Block44RuleLibrary::nextInit(Block44Simulation& sim)
{
    if (currentIndex < 0 || currentIndex >= entryCount()) {
        return false;
    }
    const int count = static_cast<int>(entryAt(currentIndex).inits.size());
    if (count <= 1) {
        return false;
    }
    currentInitIndex = (currentInitIndex + 1) % count;
    return applyInitToSimulation(sim, currentInitIndex);
}

bool Block44RuleLibrary::prevInit(Block44Simulation& sim)
{
    if (currentIndex < 0 || currentIndex >= entryCount()) {
        return false;
    }
    const int count = static_cast<int>(entryAt(currentIndex).inits.size());
    if (count <= 1) {
        return false;
    }
    currentInitIndex = (currentInitIndex - 1 + count) % count;
    return applyInitToSimulation(sim, currentInitIndex);
}

const CaWorldInit* Block44RuleLibrary::currentInitRecipe() const
{
    if (currentIndex < 0 || currentIndex >= entryCount()) {
        return nullptr;
    }
    const std::vector<CaWorldInit>& inits = entryAt(currentIndex).inits;
    if (inits.empty()) {
        return nullptr;
    }
    const int clamped = std::max(0, std::min(currentInitIndex, static_cast<int>(inits.size()) - 1));
    return &inits[static_cast<size_t>(clamped)];
}
