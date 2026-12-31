#include "CaSavePaths.h"

#include <cstdlib>
#include <filesystem>

#ifndef CA2026_SAVE_ROOT
#define CA2026_SAVE_ROOT ""
#endif

namespace fs = std::filesystem;

std::string CaSavePaths::saveRoot()
{
    if (const char* env = std::getenv("CA2026_SAVE_ROOT")) {
        if (env[0] != '\0') {
            return env;
        }
    }

    if (CA2026_SAVE_ROOT[0] != '\0') {
        return CA2026_SAVE_ROOT;
    }

    return "saves";
}

std::string CaSavePaths::engineFolder(SimulationFlavor flavor)
{
    switch (flavor) {
    case SimulationFlavor::Life3:
        return saveRoot() + "/life3";
    case SimulationFlavor::Block44:
        return saveRoot() + "/block44";
    }
    return saveRoot();
}

std::string CaSavePaths::engineLibraryPath(SimulationFlavor flavor)
{
    return engineFolder(flavor) + "/library.json";
}

bool CaSavePaths::ensureEngineFolder(SimulationFlavor flavor)
{
    std::error_code ec;
    fs::create_directories(engineFolder(flavor), ec);
    return !ec;
}
