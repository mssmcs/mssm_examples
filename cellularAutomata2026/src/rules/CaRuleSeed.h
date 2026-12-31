#ifndef CA_RULE_SEED_H
#define CA_RULE_SEED_H

#include <nlohmann/json.hpp>
#include <string>
#include <vector>

struct CaRuleSeed
{
    std::string name;
    int width{0};
    int height{0};
    std::vector<char> cells;
};

inline void to_json(nlohmann::json& j, const CaRuleSeed& seed)
{
    j = nlohmann::json{
        {"name", seed.name},
        {"width", seed.width},
        {"height", seed.height},
        {"cells", seed.cells},
    };
}

inline void from_json(const nlohmann::json& j, CaRuleSeed& seed)
{
    seed.name = j.value("name", std::string{});
    seed.width = j.value("width", 0);
    seed.height = j.value("height", 0);
    seed.cells.clear();
    if (j.contains("cells") && j["cells"].is_array()) {
        for (const auto& v : j["cells"]) {
            seed.cells.push_back(static_cast<char>(v.get<int>()));
        }
    }
}

inline bool seedMatchesGrid(const CaRuleSeed& seed, int gridWidth, int gridHeight)
{
    return seed.width == gridWidth
        && seed.height == gridHeight
        && static_cast<int>(seed.cells.size()) == gridWidth * gridHeight;
}

#endif // CA_RULE_SEED_H
