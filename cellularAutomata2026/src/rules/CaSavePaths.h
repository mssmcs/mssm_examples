#ifndef CA_SAVE_PATHS_H
#define CA_SAVE_PATHS_H

#include "SimulationFlavor.h"

#include <string>

class CaSavePaths
{
public:
    static std::string saveRoot();
    static std::string engineFolder(SimulationFlavor flavor);
    static std::string engineLibraryPath(SimulationFlavor flavor);
    static bool ensureEngineFolder(SimulationFlavor flavor);
};

#endif // CA_SAVE_PATHS_H
