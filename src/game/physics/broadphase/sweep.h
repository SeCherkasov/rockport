#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::physics {

struct SweepBox;
struct SweepSpace;

struct __attribute__((may_alias)) SweepEndpoint {
    SweepEndpoint* previous;
    SweepEndpoint* next;
    float pendingKey;
    float committedKey;
    SweepEndpoint* owner;
    SweepEndpoint** anchor;

    void Initialize(SweepEndpoint* interval, SweepEndpoint** root, float key);
    void Relink(SweepEndpoint* before, SweepEndpoint* after);
    void Detach();
    static int Sort(SweepEndpoint* first);

private:
    void InitializeArgument(SweepEndpoint* interval, SweepEndpoint** root,
                            const float& key);
    void RelinkArguments(SweepEndpoint* const& before, SweepEndpoint* const& after);
    friend SweepEndpoint* NFS_THISCALL InitializeSweepEndpoint(
        SweepEndpoint*, SweepEndpoint*, SweepEndpoint**, float);
    friend void NFS_THISCALL RelinkSweepEndpoint(
        SweepEndpoint*, SweepEndpoint*, SweepEndpoint*);
};

struct __attribute__((may_alias)) SweepInterval {
    SweepEndpoint minimum;
    SweepEndpoint maximum;
    SweepBox* box;

    void Detach();
};

struct __attribute__((may_alias)) SweepBox {
    SweepInterval x;
    SweepInterval z;
    void* owner;

    void Initialize(const SweepSpace& space, void* object, const float* position,
                    float radius);
    void Detach();

private:
    void InitializeArguments(const SweepSpace& space, void* const& object, const float*& position,
                             const float& radius);
    friend SweepBox* NFS_THISCALL InitializeAvoidanceBox(
        SweepBox*, void*, const float*, float);
    friend SweepBox* NFS_THISCALL InitializeVehicleBox(
        SweepBox*, void*, const float*, float);
};

using OverlapCallback = void(void* first, void* second, void* context);

// The game owns the root slots. This view introduces no separate registry.
struct SweepSpace {
    SweepEndpoint** xRoot;
    SweepEndpoint** zRoot;

    static SweepSpace Avoidance();
    static SweepSpace Vehicles();
    void Sort() const;
    OverlapCallback* ForEachOverlap(unsigned char useX, OverlapCallback* callback,
                                    void* context) const;

private:
    OverlapCallback* ForEachOverlapArguments(const unsigned char& useX,
        OverlapCallback*& callback, void* const& context) const;
    friend OverlapCallback* EnumerateAvoidanceOverlaps(
        unsigned char, OverlapCallback*, void*);
    friend OverlapCallback* EnumerateVehicleOverlaps(
        unsigned char, OverlapCallback*, void*);
};

#if defined(__i386__)
static_assert(sizeof(SweepEndpoint) == 0x18);
static_assert(offsetof(SweepEndpoint, pendingKey) == 0x08);
static_assert(offsetof(SweepEndpoint, committedKey) == 0x0c);
static_assert(offsetof(SweepEndpoint, owner) == 0x10);
static_assert(offsetof(SweepEndpoint, anchor) == 0x14);
static_assert(sizeof(SweepInterval) == 0x34);
static_assert(offsetof(SweepInterval, maximum) == 0x18);
static_assert(offsetof(SweepInterval, box) == 0x30);
static_assert(sizeof(SweepBox) == 0x6c);
static_assert(offsetof(SweepBox, z) == 0x34);
static_assert(offsetof(SweepBox, owner) == 0x68);
#else
static_assert(sizeof(SweepEndpoint) == 0x28);
static_assert(offsetof(SweepEndpoint, pendingKey) == 0x10);
static_assert(offsetof(SweepEndpoint, committedKey) == 0x14);
static_assert(offsetof(SweepEndpoint, owner) == 0x18);
static_assert(offsetof(SweepEndpoint, anchor) == 0x20);
static_assert(sizeof(SweepInterval) == 0x58);
static_assert(offsetof(SweepInterval, maximum) == 0x28);
static_assert(offsetof(SweepInterval, box) == 0x50);
static_assert(sizeof(SweepBox) == 0xb8);
static_assert(offsetof(SweepBox, z) == 0x58);
static_assert(offsetof(SweepBox, owner) == 0xb0);
#endif

}  // namespace nfs::physics
