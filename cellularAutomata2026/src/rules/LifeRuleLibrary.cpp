#include "LifeRuleLibrary.h"



#include "CaGridDefaults.h"

#include "CaRuleSeed.h"

#include "LifeSimulation.h"



#include <algorithm>
#include <fstream>
#include <stdexcept>



namespace {

CaWorldInit buildInitToSave(LifeSimulation& sim, const CaWorldInit& initRecipe, bool initFromProvenance)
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

    return makeDefaultRandomRect(sim.width(), sim.height(), 0);
}

bool lifeRulesMatch(const LifeRuleEntry& entry, LifeSimulation& sim)
{
    if (!sim.ruleSet()) {
        return false;
    }

    const auto& table = sim.ruleSet()->ruleTable();
    return static_cast<int>(entry.rule.size()) == LifeRuleLibrary::kBinaryRuleSize
           && static_cast<int>(table.size()) == LifeRuleLibrary::kBinaryRuleSize && entry.rule == table;
}

} // namespace



VectorRuleSet::VectorRuleSet(int cellBaseIn, std::vector<char> rule)

    : table{std::move(rule)}

    , base{cellBaseIn}

{

}



char VectorRuleSet::apply(uint32_t encodedNeighbors) const

{

    if (encodedNeighbors >= table.size()) {

        return 0;

    }

    return table[encodedNeighbors];

}



const LifeRuleEntry& LifeRuleLibrary::entryAt(int index) const

{

    return entries.at(static_cast<size_t>(index));

}



LifeRuleEntry& LifeRuleLibrary::entryAt(int index)

{

    return entries.at(static_cast<size_t>(index));

}



namespace {



bool readLifeEntryV2(const nlohmann::json& item, LifeRuleEntry& entry)

{

    entry.note = item.value("note", std::string{});

    entry.rating = item.value("rating", 0);

    entry.rule.clear();

    entry.inits.clear();



    if (!item.contains("rule") || !item["rule"].is_array()) {

        return false;

    }



    for (const auto& v : item["rule"]) {

        entry.rule.push_back(static_cast<char>(v.get<int>()));

    }



    if (static_cast<int>(entry.rule.size()) != LifeRuleLibrary::kBinaryRuleSize) {

        return false;

    }



    if (item.contains("world") && item["world"].is_object()) {

        from_json(item["world"], entry.world);

        entry.world.width = oddDimension(entry.world.width);

        entry.world.height = oddDimension(entry.world.height);

    }



    if (item.contains("inits") && item["inits"].is_array()) {

        for (const auto& initJson : item["inits"]) {

            CaWorldInit init;

            from_json(initJson, init);

            entry.inits.push_back(std::move(init));

        }

    }



    return true;

}



bool readLifeEntryV1(const nlohmann::json& item, LifeRuleEntry& entry, int fallbackGridW, int fallbackGridH)

{

    entry.note = item.value("note", std::string{});

    entry.rating = item.value("rating", 0);

    entry.rule.clear();

    entry.inits.clear();

    entry.world = CaWorldEnvelope{};

    entry.world.width = fallbackGridW;

    entry.world.height = fallbackGridH;

    entry.world.toroidal = true;



    if (!item.contains("rule") || !item["rule"].is_array()) {

        return false;

    }



    for (const auto& v : item["rule"]) {

        entry.rule.push_back(static_cast<char>(v.get<int>()));

    }



    if (static_cast<int>(entry.rule.size()) != LifeRuleLibrary::kBinaryRuleSize) {

        return false;

    }



    if (item.contains("seeds") && item["seeds"].is_array()) {

        for (const auto& seedJson : item["seeds"]) {

            CaRuleSeed seed;

            from_json(seedJson, seed);

            if (seed.width > 0 && seed.height > 0 && !seed.cells.empty()) {

                entry.world.width = oddDimension(seed.width);

                entry.world.height = oddDimension(seed.height);

                entry.inits.push_back(liveBoundsFromFullGrid(seed.width, seed.height, seed.cells));

            }

        }

    }



    return true;

}



void writeLifeEntry(nlohmann::json& item, LifeRuleEntry entry)
{
    for (CaWorldInit& init : entry.inits) {
        normalizeStampInit(init);
    }

    item["note"] = entry.note;
    item["rating"] = entry.rating;
    item["rule"] = entry.rule;
    item["world"] = entry.world;
    if (!entry.inits.empty()) {
        item["inits"] = entry.inits;
    }
}

bool applyInitAtIndex(LifeSimulation& sim, const std::vector<CaWorldInit>& inits, int initIndex)
{
    if (inits.empty()) {
        return false;
    }

    const int clamped = std::max(0, std::min(initIndex, static_cast<int>(inits.size()) - 1));
    sim.applyWorldInit(inits[static_cast<size_t>(clamped)]);
    return true;
}



} // namespace



bool LifeRuleLibrary::loadFromFile(const std::string& path)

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

        if (doc["engine"].get<std::string>() != "life3") {

            return false;

        }

    }



    const int formatVersion = doc.value("formatVersion", 1);



    if (!doc.contains("entries") || !doc["entries"].is_array()) {

        entries.clear();

        currentIndex = -1;

        return true;

    }



    std::vector<LifeRuleEntry> loaded;

    for (const auto& item : doc["entries"]) {

        LifeRuleEntry entry;

        const bool ok = formatVersion >= 2

            ? readLifeEntryV2(item, entry)

            : readLifeEntryV1(item, entry, kDefaultLifeGridSize, kDefaultLifeGridSize);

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



bool LifeRuleLibrary::saveToFile(const std::string& path) const

{

    nlohmann::json doc;

    doc["engine"] = "life3";

    doc["formatVersion"] = kFormatVersion;

    doc["entries"] = nlohmann::json::array();



    for (const auto& entry : entries) {

        nlohmann::json item;

        writeLifeEntry(item, entry);

        doc["entries"].push_back(std::move(item));

    }



    std::ofstream out(path);

    if (!out) {

        return false;

    }



    out << doc.dump(2);

    return out.good();

}



bool LifeRuleLibrary::selectIndex(int index)

{

    if (index < 0 || index >= entryCount()) {

        return false;

    }

    currentIndex = index;

    currentInitIndex = 0;

    return true;

}



bool LifeRuleLibrary::nextIndex()

{

    if (entryCount() == 0) {

        return false;

    }

    currentIndex = (currentIndex + 1) % entryCount();

    currentInitIndex = 0;

    return true;

}



bool LifeRuleLibrary::prevIndex()

{

    if (entryCount() == 0) {

        return false;

    }

    currentIndex = (currentIndex - 1 + entryCount()) % entryCount();

    currentInitIndex = 0;

    return true;

}



bool LifeRuleLibrary::saveCurrentFromSimulation(LifeSimulation& sim,

                                                  const CaWorldInit& initRecipe,

                                                  bool initFromProvenance)

{

    if (!sim.ruleSet()) {

        return false;

    }



    const std::vector<char>& ruleTable = sim.ruleSet()->ruleTable();

    if (static_cast<int>(ruleTable.size()) != kBinaryRuleSize) {

        return false;

    }



    CaWorldInit initToSave = buildInitToSave(sim, initRecipe, initFromProvenance);



    if (currentIndex >= 0 && currentIndex < entryCount()) {

        LifeRuleEntry& entry = entryAt(currentIndex);

        if (lifeRulesMatch(entry, sim)) {

            for (const CaWorldInit& existing : entry.inits) {

                if (initRecipesEqual(initToSave, existing)) {

                    return true;

                }

            }



            entry.inits.push_back(std::move(initToSave));

            currentInitIndex = static_cast<int>(entry.inits.size()) - 1;

            entry.world.width = oddDimension(sim.width());

            entry.world.height = oddDimension(sim.height());

            entry.world.toroidal = sim.isToroidal();

            return true;

        }

    }



    LifeRuleEntry entry;

    entry.note = initRecipe.name.empty() ? "saved rule" : initRecipe.name;

    entry.rating = 0;

    entry.rule = ruleTable;

    entry.world.width = oddDimension(sim.width());

    entry.world.height = oddDimension(sim.height());

    entry.world.toroidal = sim.isToroidal();

    entry.inits.push_back(std::move(initToSave));



    entries.push_back(std::move(entry));

    currentIndex = entryCount() - 1;

    currentInitIndex = 0;



    return true;

}



bool LifeRuleLibrary::applyIndexToSimulation(int index, LifeSimulation& sim)

{

    if (!selectIndex(index)) {

        return false;

    }

    return applyCurrentToSimulation(sim);

}



bool LifeRuleLibrary::applyCurrentToSimulation(LifeSimulation& sim) const

{

    if (currentIndex < 0 || currentIndex >= entryCount()) {

        return false;

    }



    const LifeRuleEntry& entry = entryAt(currentIndex);



    if (entry.world.width > 0 && entry.world.height > 0) {

        const int w = oddDimension(entry.world.width, sim.width());

        const int h = oddDimension(entry.world.height, sim.height());

        if (sim.width() != w || sim.height() != h) {

            sim.resizeGrid(w, h);

        }

        sim.setToroidal(entry.world.toroidal);

    }



    sim.setRuleSet(std::make_shared<VectorRuleSet>(2, entry.rule));

    if (applyInitAtIndex(sim, entry.inits, currentInitIndex)) {
        return true;
    }

    sim.randomizeWorld();

    return true;
}

int LifeRuleLibrary::initCountForCurrentEntry() const
{
    if (currentIndex < 0 || currentIndex >= entryCount()) {
        return 0;
    }
    return static_cast<int>(entryAt(currentIndex).inits.size());
}

bool LifeRuleLibrary::applyInitToSimulation(LifeSimulation& sim, int initIndex) const
{
    if (currentIndex < 0 || currentIndex >= entryCount()) {
        return false;
    }
    return applyInitAtIndex(sim, entryAt(currentIndex).inits, initIndex);
}

bool LifeRuleLibrary::nextInit(LifeSimulation& sim)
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

bool LifeRuleLibrary::prevInit(LifeSimulation& sim)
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

const CaWorldInit* LifeRuleLibrary::currentInitRecipe() const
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
