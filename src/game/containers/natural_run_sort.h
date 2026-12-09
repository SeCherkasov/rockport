#pragma once

namespace nfs::containers {
// Existing context-aware stable natural-run sort; the algorithm and scratch
// layout retain the original 0x0084C1E0 contract.
class NaturalRunSort final {
public:
    using Compare = int(void* context, const void* left, const void* right);
    static void Sort(void* context, void* base, int count, int width, Compare*)
        __attribute__((noipa));
};
}
