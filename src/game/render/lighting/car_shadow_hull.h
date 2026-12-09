#pragma once
#include "core/original.h"

namespace nfs::render {
struct ShadowHullArguments;
struct ShadowHullFrame;

// Borrows one car's ground probe and the existing fixed hull workspaces.
// The operation owns no allocations or graphics resources.
class CarShadowHull final {
public:
    explicit CarShadowHull(void* car) : car_(car) {}
    void BuildIncoming(volatile ShadowHullArguments&);
    static int SmoothIncoming(const volatile int& count);
    static const float* ProjectedCoordinates();
    static const float* SmoothedCoordinates();
private:
    void BuildTopology(ShadowHullFrame&);
    void ProjectSharedHeight(ShadowHullFrame&);
    void ProjectPointHeights(ShadowHullFrame&);
    void* car_;
};

// Original thiscall six-word and cdecl one-word entry contracts.
void NFS_THISCALL BuildCarShadowHull(void* car, void* points, void* piece,
    int* count, unsigned heightBits, unsigned toleranceBits, int wholeRun);
int SmoothCarShadowHull(int count);
} // namespace nfs::render
