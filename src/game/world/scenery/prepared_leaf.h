#pragma once

namespace nfs::world {

struct PreparedSceneryProbe {
    void* record;
    int sort;
    float carried[4];
    float planar[2];
};

// A private result of the read-only half of 0x00729120. Shared cursors,
// allocators, the billboard axis and probe slots are touched only at replay.
struct PreparedSceneryLeaf {
    void* record;
    void* chosen;
    int state;
    bool matrixPrepared;
    alignas(16) float matrix[16];
    // A bounded prefix covers the common lights without allocating per leaf.
    // Additional probes keep the original serial arithmetic and slot order.
    void* probeInner;
    unsigned probeCount;
    PreparedSceneryProbe probes[4];
};

void PrepareSceneryLeaf(void* header, int leaf, void* listener, int state,
                        PreparedSceneryLeaf& prepared, bool prepareMatrix = true);
void PublishSceneryLeaf(const PreparedSceneryLeaf& prepared, void* listener);

}  // namespace nfs::world
