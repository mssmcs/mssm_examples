#ifndef CA_WORLD_INIT_H
#define CA_WORLD_INIT_H

#include "Grid.h"

#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <vector>

struct CaWorldEnvelope
{
    int width{128};
    int height{128};
    bool toroidal{true};
};

struct CaWorldInit
{
    std::string name;
    std::string kind;

    std::string anchor{"center"};
    int x{0};
    int y{0};
    int rectWidth{24};
    int rectHeight{24};
    double pctLive{0.25};
    uint64_t rngSeed{0};
    int algoVersion{1};

    std::string symmetry;
    int extent{9};

    int patW{0};
    int patH{0};
    std::vector<char> stampCells;

    int lbX{0};
    int lbY{0};
    int lbWidth{0};
    int lbHeight{0};
    std::vector<char> cells;
};

inline void to_json(nlohmann::json& j, const CaWorldEnvelope& world)
{
    j = nlohmann::json{
        {"width", world.width},
        {"height", world.height},
        {"toroidal", world.toroidal},
    };
}

inline void from_json(const nlohmann::json& j, CaWorldEnvelope& world)
{
    world.width = j.value("width", 128);
    world.height = j.value("height", 128);
    world.toroidal = j.value("toroidal", true);
}

void to_json(nlohmann::json& j, const CaWorldInit& init);
void from_json(const nlohmann::json& j, CaWorldInit& init);

CaWorldInit makeDefaultRandomRect(int gridW, int gridH, uint64_t rngSeed);
CaWorldInit makeSmallRandomRect(int gridW, int gridH, uint64_t rngSeed);
int defaultSymmetricStampSize(bool block44);
CaWorldInit makeSymmetricRandomInit(const std::string& symmetry,
                                    double pctLive,
                                    uint64_t rngSeed,
                                    int stampSize);
CaWorldInit makeInlineStampInit(const std::string& name,
                                int width,
                                int height,
                                std::vector<char> cells,
                                const std::string& anchor = "center");

void normalizeStampInit(CaWorldInit& init);

bool initRecipesEqual(const CaWorldInit& a, const CaWorldInit& b);

void applyWorldInit(Grid<char>& grid, const CaWorldInit& init);
bool computeLiveBounds(const Grid<char>& grid, CaWorldInit& out);
CaWorldInit liveBoundsFromFullGrid(int gridW, int gridH, const std::vector<char>& cells);

#endif // CA_WORLD_INIT_H
