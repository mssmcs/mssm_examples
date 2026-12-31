#ifndef RING_BUFFER_WORLD_HISTORY_H
#define RING_BUFFER_WORLD_HISTORY_H

#include "IWorldHistory.h"

#include <vector>

class RingBufferWorldHistory : public IWorldHistory
{
    struct Snapshot {
        std::vector<char> cells;
        int width{0};
        int height{0};
    };

    std::vector<Snapshot> ring;
    int head{0};
    int count{0};
    int capacity;

public:
    explicit RingBufferWorldHistory(int capacity = 256);

    void pushSnapshot(const std::vector<char>& cells, int width, int height) override;
    bool getSnapshot(int stepsAgo, std::vector<char>& out, int& width, int& height) const override;
    int snapshotCount() const override { return count; }
    void clear() override;
};

#endif // RING_BUFFER_WORLD_HISTORY_H
