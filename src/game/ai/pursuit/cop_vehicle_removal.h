#pragma once

namespace nfs::ai {
struct AICopManager;
namespace cop {
struct VehicleTable;
// Native entry stages borrow the manager and its externally owned vehicle.
struct VehicleRemoval {
    __attribute__((noipa, force_align_arg_pointer))
    static void* Detach(AICopManager*, void*, const VehicleTable*);
    __attribute__((noipa, force_align_arg_pointer))
    static unsigned* Reset(AICopManager*, void*, void*, const VehicleTable*);
};
}  // namespace cop
}  // namespace nfs::ai
