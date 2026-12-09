#include "game/ai/targets/target.h"
#include "core/hook.h"

namespace nfs::ai {
struct TargetEntries {
    static void Vehicle(AITarget* target, void* const& vehicle) {
        target->AcquireVehicleArgument(vehicle);
    }
    static void Point(AITarget* target, const unsigned* const& point) {
        target->AcquirePointArgument(point);
    }
    static void MovingPoint(AITarget* target, const unsigned* const& point,
                            const unsigned* const& velocity) {
        target->AcquireMovingPointArguments(point, velocity);
    }
    static void TrackFor(void* const& vehicle) { AITarget::TrackForArgument(vehicle); }
};

void NFS_THISCALL Construct_409e60(void* target) { static_cast<AITarget*>(target)->Clear(); }
long double NFS_THISCALL GetSpeed_409ed0(void* target) {
    return static_cast<AITarget*>(target)->GetSpeed();
}
const float* NFS_THISCALL GetLinearVelocity_409ef0(void* target) {
    return static_cast<AITarget*>(target)->GetLinearVelocity();
}
void NFS_THISCALL TrackTarget_4180f0(void* target) { static_cast<AITarget*>(target)->Track(); }
void TrackAll_4237f0() { AITarget::TrackAll(); }

// Pass the original caller cells, including words aliased by Clear/vector copy.
__attribute__((naked)) void NFS_THISCALL Aquire_423860(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4" :: "i"(&TargetEntries::Vehicle));
}
__attribute__((naked)) void NFS_THISCALL Aquire_4238b0(void*, const unsigned*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4" :: "i"(&TargetEntries::Point));
}
__attribute__((naked)) void NFS_THISCALL Aquire_423900(void*, const unsigned*, const unsigned*) {
    asm volatile("lea 8(%%esp),%%eax\n\tlea 4(%%esp),%%edx\n\t"
                 "push %%eax\n\tpush %%edx\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 12(%%esp),%%esp\n\tret $8" :: "i"(&TargetEntries::MovingPoint));
}
__attribute__((naked)) void TrackFor_4237a0(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret" :: "i"(&TargetEntries::TrackFor));
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x00409e60, nfs::ai::Construct_409e60);
NFS_DIAGNOSTIC_CODE(0x00409e60, nfs::ai::Construct_409e60);
NFS_BIND_CODE(0x00409ed0, nfs::ai::GetSpeed_409ed0);
NFS_DIAGNOSTIC_CODE(0x00409ed0, nfs::ai::GetSpeed_409ed0);
NFS_BIND_CODE(0x00409ef0, nfs::ai::GetLinearVelocity_409ef0);
NFS_DIAGNOSTIC_CODE(0x00409ef0, nfs::ai::GetLinearVelocity_409ef0);
NFS_BIND_CODE(0x004180f0, nfs::ai::TrackTarget_4180f0);
NFS_DIAGNOSTIC_CODE(0x004180f0, nfs::ai::TrackTarget_4180f0);
NFS_BIND_CODE(0x004237a0, nfs::ai::TrackFor_4237a0);
NFS_DIAGNOSTIC_CODE(0x004237a0, nfs::ai::TrackFor_4237a0);
NFS_BIND_CODE(0x004237f0, nfs::ai::TrackAll_4237f0);
NFS_DIAGNOSTIC_CODE(0x004237f0, nfs::ai::TrackAll_4237f0);
NFS_BIND_CODE(0x00423860, nfs::ai::Aquire_423860);
NFS_DIAGNOSTIC_CODE(0x00423860, nfs::ai::Aquire_423860);
NFS_BIND_CODE(0x004238b0, nfs::ai::Aquire_4238b0);
NFS_DIAGNOSTIC_CODE(0x004238b0, nfs::ai::Aquire_4238b0);
NFS_BIND_CODE(0x00423900, nfs::ai::Aquire_423900);
NFS_DIAGNOSTIC_CODE(0x00423900, nfs::ai::Aquire_423900);
