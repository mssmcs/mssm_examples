#include "RingBufferWorldHistory.h"

RingBufferWorldHistory::RingBufferWorldHistory(int capacityIn)
    : ring(static_cast<size_t>(capacityIn))
    , capacity(capacityIn)
{
}

void RingBufferWorldHistory::pushSnapshot(const std::vector<char>& cells, int width, int height)
{
    ring[head] = Snapshot{cells, width, height};
    head = (head + 1) % capacity;
    if (count < capacity) {
        count++;
    }
}

bool RingBufferWorldHistory::getSnapshot(int stepsAgo, std::vector<char>& out, int& width, int& height) const
{
    if (stepsAgo < 0 || stepsAgo >= count) {
        return false;
    }

    const int idx = (head - 1 - stepsAgo + capacity * 2) % capacity;
    out = ring[idx].cells;
    width = ring[idx].width;
    height = ring[idx].height;
    return true;
}

void RingBufferWorldHistory::clear()
{
    head = 0;
    count = 0;
}
