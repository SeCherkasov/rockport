#include "game/physics/broadphase/sweep.h"

#include "core/hook.h"

namespace nfs::physics {

SweepEndpoint* NFS_THISCALL InitializeSweepEndpoint(SweepEndpoint* self,
    SweepEndpoint* owner, SweepEndpoint** anchor, float key) {
    self->InitializeArgument(owner, anchor, key);
    return self;
}

void NFS_THISCALL RelinkSweepEndpoint(SweepEndpoint* self,
                                     SweepEndpoint* before, SweepEndpoint* after) {
    self->RelinkArguments(before, after);
}

int SortSweepEndpoints(SweepEndpoint* first) {
    return SweepEndpoint::Sort(first);
}

void NFS_THISCALL DetachSweepInterval(SweepInterval* self) {
    self->Detach();
}

SweepBox* NFS_THISCALL InitializeAvoidanceBox(SweepBox* self, void* owner,
                                            const float* position, float radius) {
    self->InitializeArguments(SweepSpace::Avoidance(), owner, position, radius);
    return self;
}

SweepBox* NFS_THISCALL InitializeVehicleBox(SweepBox* self, void* owner,
                                           const float* position, float radius) {
    self->InitializeArguments(SweepSpace::Vehicles(), owner, position, radius);
    return self;
}

OverlapCallback* EnumerateAvoidanceOverlaps(unsigned char useX,
                                          OverlapCallback* callback, void* context) {
    return SweepSpace::Avoidance().ForEachOverlapArguments(useX, callback, context);
}

OverlapCallback* EnumerateVehicleOverlaps(unsigned char useX,
                                        OverlapCallback* callback, void* context) {
    return SweepSpace::Vehicles().ForEachOverlapArguments(useX, callback, context);
}

}  // namespace nfs::physics

NFS_BIND_CODE(0x0041c1d0, nfs::physics::InitializeSweepEndpoint);
NFS_DIAGNOSTIC_CODE(0x0041c1d0, nfs::physics::InitializeSweepEndpoint);
NFS_BIND_CODE(0x006a6130, nfs::physics::InitializeSweepEndpoint);
NFS_DIAGNOSTIC_CODE(0x006a6130, nfs::physics::InitializeSweepEndpoint);
NFS_BIND_CODE(0x0040d910, nfs::physics::RelinkSweepEndpoint);
NFS_DIAGNOSTIC_CODE(0x0040d910, nfs::physics::RelinkSweepEndpoint);
NFS_BIND_CODE(0x00695520, nfs::physics::RelinkSweepEndpoint);
NFS_DIAGNOSTIC_CODE(0x00695520, nfs::physics::RelinkSweepEndpoint);
NFS_BIND_CODE(0x0041c260, nfs::physics::SortSweepEndpoints);
NFS_DIAGNOSTIC_CODE(0x0041c260, nfs::physics::SortSweepEndpoints);
NFS_BIND_CODE(0x006a61c0, nfs::physics::SortSweepEndpoints);
NFS_DIAGNOSTIC_CODE(0x006a61c0, nfs::physics::SortSweepEndpoints);
NFS_BIND_CODE(0x0041ead0, nfs::physics::DetachSweepInterval);
NFS_DIAGNOSTIC_CODE(0x0041ead0, nfs::physics::DetachSweepInterval);
NFS_BIND_CODE(0x006a6d20, nfs::physics::DetachSweepInterval);
NFS_DIAGNOSTIC_CODE(0x006a6d20, nfs::physics::DetachSweepInterval);
NFS_BIND_CODE(0x0042c890, nfs::physics::InitializeAvoidanceBox);
NFS_DIAGNOSTIC_CODE(0x0042c890, nfs::physics::InitializeAvoidanceBox);
NFS_BIND_CODE(0x006b4cc0, nfs::physics::InitializeVehicleBox);
NFS_DIAGNOSTIC_CODE(0x006b4cc0, nfs::physics::InitializeVehicleBox);
NFS_BIND_CODE(0x0042d3b0, nfs::physics::EnumerateAvoidanceOverlaps);
NFS_DIAGNOSTIC_CODE(0x0042d3b0, nfs::physics::EnumerateAvoidanceOverlaps);
NFS_BIND_CODE(0x006b4fa0, nfs::physics::EnumerateVehicleOverlaps);
NFS_DIAGNOSTIC_CODE(0x006b4fa0, nfs::physics::EnumerateVehicleOverlaps);
