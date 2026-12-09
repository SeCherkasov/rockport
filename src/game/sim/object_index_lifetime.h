#pragma once

#include "core/original.h"

namespace nfs::sim {

// Owns the lifetime stages of ten native-stride simulation index slots.
// Element headers and allocation remain with their existing policy bodies.
struct SimulationObjectIndexSlots {
    static void Initialize();
    static void Destroy();
    static void* ConstructSlots(void* storage);
    static void DestroySlots(void* storage);
    // Native faces point eight bytes past the word stored in each index.
    static unsigned NFS_THISCALL AdmitFace(void* face, unsigned index);
    static unsigned* NFS_THISCALL RemoveFace(void* face, unsigned index);
    // This physical boundary borrows its two caller cells for the erase tail.
    static unsigned* NFS_THISCALL Remove(void* storage, unsigned value, unsigned index);
    static void* FirstObject(unsigned index);
    static bool AnyBusy();
};

}  // namespace nfs::sim
