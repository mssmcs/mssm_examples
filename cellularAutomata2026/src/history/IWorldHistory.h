#ifndef I_WORLD_HISTORY_H
#define I_WORLD_HISTORY_H

#include <vector>

class IWorldHistory
{
public:
    virtual ~IWorldHistory() = default;

    virtual void pushSnapshot(const std::vector<char>& cells, int width, int height) = 0;
    virtual bool getSnapshot(int stepsAgo, std::vector<char>& out, int& width, int& height) const = 0;
    virtual int snapshotCount() const = 0;
    virtual void clear() = 0;
};

#endif // I_WORLD_HISTORY_H
