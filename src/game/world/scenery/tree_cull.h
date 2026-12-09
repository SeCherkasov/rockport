#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace nfs::world::detail {

struct CullLeaf {
    unsigned short index;
    unsigned char state;
};
struct CullResult {
    // Fixed storage is reused across views; an incomplete result is never replayed.
    std::array<CullLeaf, 2048> leaves;
    unsigned count = 0, nodes = 0;
    bool complete = false;
};

// Same immediate-leaf/deferred-node LIFO order and byte states as 0x00729640.
// Box is the original classifier (including its FLOAT spills), never a new formula.
template<class Box>
void CollectTreeCull(const void* root, unsigned nodeCount, unsigned leafCount,
                     Box&& box, CullResult& result) {
    result.count = result.nodes = 0;
    result.complete = false;
    if (!root || !nodeCount || nodeCount > 32768 || !leafCount) return;
    unsigned nodes[64]{};
    unsigned char states[64]{};
    unsigned depth = 1;
    states[0] = 1;
    const auto* bytes = static_cast<const unsigned char*>(root);
    do {
        --depth;
        unsigned char state = states[depth];
        const unsigned nodeIndex = nodes[depth];
        if (nodeIndex >= nodeCount || ++result.nodes > nodeCount) return;
        const auto* node = bytes + nodeIndex * 36u;
        if (state == 1) {
            unsigned low[3], high[3];
            std::memcpy(low, node, sizeof(low));
            std::memcpy(high, node + 12, sizeof(high));
            state = static_cast<unsigned char>(box(low, high));
        }
        if (state != 0) {
            short childCount;
            std::memcpy(&childCount, node + 24, sizeof(childCount));
            if (childCount < 0 || childCount > 5) return;
            for (int index = 0; index < childCount; ++index) {
                short child;
                std::memcpy(&child, node + 26 + index * 2, sizeof(child));
                if (child >= 0) {
                    if (static_cast<unsigned>(child) >= leafCount ||
                        result.count == result.leaves.size()) return;
                    result.leaves[result.count++] = {
                        static_cast<unsigned short>(child), state};
                } else {
                    if (depth == 64) return;
                    const unsigned next = static_cast<unsigned>(-static_cast<int>(child));
                    if (next >= nodeCount) return;
                    nodes[depth] = next;
                    states[depth++] = state;
                }
            }
        }
    } while (depth != 0);
    result.complete = true;
}
}  // namespace nfs::world::detail

namespace nfs::world {
bool TryParallelTreeCull(void* const* sections, unsigned count, void* listener);
}  // namespace nfs::world
