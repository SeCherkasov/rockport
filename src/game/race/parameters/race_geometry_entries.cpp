#include "game/race/parameters/race_parameters.h"
#include "game/race/parameters/collection_geometry.h"
#include "core/hook.h"
#include "core/original.h"

extern "C" void* nfs_race_heading_encoded(void* owner, void* out, unsigned bias)
    __asm__("nfs_race_heading_encoded");
extern "C" __attribute__((noipa)) void* nfs_race_heading_encoded(
    void* owner, void* out, unsigned bias) {
    ::nfs::race::CollectionGeometry::HeadingFromRotationEncoded(
        *static_cast<::nfs::attrib::CollectionHandle*>(owner), out, bias);
    return out;
}

namespace nfs::attrib {
void* NFS_STDCALL ReadSwappedPosition_5dcca0(void* owner, void* destination) {
    return ::nfs::race::CollectionGeometry::RemapPosition(
        *static_cast<CollectionHandle*>(owner), destination);
}
// Transport the float word without FLD before the attribute callback. The
// original also leaves the destination pointer in EAX (0x005DCE00).
__attribute__((naked, noipa)) void NFS_STDCALL HeadingFromRotation_5dcd00(
    void*, void*, float) {
    __asm__ volatile(
        "pushl %ebp\n\t"
        "movl %esp,%ebp\n\t"
        "andl $-16,%esp\n\t"
        "subl $4,%esp\n\t"
        "pushl 16(%ebp)\n\t"
        "pushl 12(%ebp)\n\t"
        "pushl 8(%ebp)\n\t"
        "call nfs_race_heading_encoded\n\t"
        "movl %ebp,%esp\n\t"
        "popl %ebp\n\t"
        "ret $12");
}
}
namespace nfs::race {
void NFS_THISCALL GRaceParameters_GetBoundingBox(void* self, float* low, float* high) {
    static_cast<RaceParameters*>(self)->BoundingBox(low, high);
}
}

NFS_BIND_CODE(0x005dcca0, nfs::attrib::ReadSwappedPosition_5dcca0);
NFS_DIAGNOSTIC_CODE(0x005dcca0, nfs::attrib::ReadSwappedPosition_5dcca0);
NFS_BIND_CODE(0x005dcd00, nfs::attrib::HeadingFromRotation_5dcd00);
NFS_DIAGNOSTIC_CODE(0x005dcd00, nfs::attrib::HeadingFromRotation_5dcd00);
NFS_BIND_CODE(0x005fcea0, nfs::race::GRaceParameters_GetBoundingBox);
NFS_DIAGNOSTIC_CODE(0x005fcea0, nfs::race::GRaceParameters_GetBoundingBox);
