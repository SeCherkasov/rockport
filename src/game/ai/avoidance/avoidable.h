#pragma once

#include "game/containers/linked_list.h"
#include "game/physics/broadphase/sweep.h"

namespace nfs::ai {

using SweepProxy = physics::SweepBox;

// Embedded avoidance interface shared by AI vehicles and physical cars.
struct __attribute__((may_alias)) Avoidable {
    unsigned vtable;
    SweepProxy* proxy;
    containers::NodeList overlaps;
    void* owner;

    Avoidable* Initialize(void* vehicle);
    void Destroy();
    Avoidable* Delete(const unsigned& flags);
    void ClearOverlaps();
    bool QueryBounds(float* position, float* radius);

private:
    struct Lifetime;
    Avoidable* InitializeArgument(void* const& vehicle);
    static void Construct(void* payload);
    static void Destruct(void* payload);
    static void ReleaseList(void* payload);
    void RemoveReferences();
    friend Avoidable* NFS_THISCALL ConstructAvoidable(void*, void*);
};

class AvoidanceSystem {
public:
    static void Register(Avoidable* avoidable);
    static void Unregister(Avoidable* avoidable);
    static void RecordOverlap(Avoidable* first, Avoidable* second);
    static void Update(void* context);

private:
    static containers::NodeList& Registry();
    static void RecordOverlapArguments(void* const& first, void* const& second);
    friend void RecordAvoidableOverlap(void*, void*);
};

static_assert(sizeof(Avoidable) == 0x18);
static_assert(offsetof(Avoidable, proxy) == 4);
static_assert(offsetof(Avoidable, overlaps) == 8);
static_assert(offsetof(Avoidable, owner) == 0x14);

}  // namespace nfs::ai
