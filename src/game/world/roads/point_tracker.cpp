#include "game/world/scenery/visible_section_boundaries.h"
#include "game/world/roads/point_tracker.h"

namespace nfs::math {
float NFS_THISCALL DistanceToOutline_7248a0(void* boundary, const float* point);
}
namespace nfs::world {
bool NFS_THISCALL PointInsideRegion_7247a0(void* boundary, const float* point);

namespace {
bool NeedsRefresh(PointTracker* self, const float* point,
                  const volatile unsigned* slack) {
    unsigned refresh;
    // 72C6B7..72C6E2: keep both differences, sqrt and threshold wide.
    // TEST C0 takes unordered comparisons into the refresh path as well.
    asm volatile("flds (%%edi)\n\tfsubs (%%esi)\n\t"
                 "flds 4(%%edi)\n\tfsubs 4(%%esi)\n\t"
                 "fld %%st(0)\n\tfmul %%st(1), %%st\n\t"
                 "fld %%st(2)\n\tfmul %%st(3), %%st\n\t"
                 "faddp %%st, %%st(1)\n\tfsqrt\n\t"
                 "fstp %%st(2)\n\tfstp %%st(0)\n\t"
                 "flds (%%ebx)\n\tfadds 12(%%esi)\n\tfcompp\n\t"
                 "fnstsw %%ax\n\ttestb $1, %%ah\n\t"
                 "setne %%al\n\tmovzbl %%al, %%eax"
                 : "=a"(refresh)
                 : "S"(self), "D"(point), "b"(slack)
                 : "cc", "memory", "st", "st(1)", "st(2)", "st(3)");
    return refresh != 0;
}

void* PublishPoint(PointTracker* self, const float* point) {
    void* boundary;
    // 72C6E4..72C6F1: the boundary read precedes the y FSTP32;
    // x is carried as a raw word even when input aliases the tracker.
    asm volatile("flds 4(%%edi)\n\tmovl (%%edi), %%eax\n\t"
                 "movl 8(%%esi), %%ecx\n\tfstps 4(%%esi)\n\t"
                 "testl %%ecx, %%ecx\n\tmovl %%eax, (%%esi)"
                 : "=c"(boundary)
                 : "S"(self), "D"(point)
                 : "eax", "cc", "memory", "st");
    return boundary;
}
} // namespace

bool NFS_THISCALL PointTracker::RefreshArguments(
    PointTracker* self, const volatile unsigned* arguments) {
    const auto* const point = reinterpret_cast<const float*>(arguments[0]);
    if (!NeedsRefresh(self, point, arguments + 2)) return false;

    void* const previous = PublishPoint(self, point);
    const auto* const position = reinterpret_cast<const float*>(self);
    if (previous != nullptr && PointInsideRegion_7247a0(previous, position)) {
        // The callback may replace the tracker's boundary.
        self->radius = math::DistanceToOutline_7248a0(self->boundary, position);
        return false;
    }

    // Original S+8 is read only after the existing-boundary callback fails.
    void* const manager = reinterpret_cast<void*>(arguments[1]);
    void* const found = FindVisibleSectionBoundary(
        static_cast<SceneryBoundaryLinks*>(manager), position);
    self->boundary = found;
    if (found != nullptr) {
        self->radius = math::DistanceToOutline_7248a0(found, position);
    } else {
        // The closest lookup writes the actual radius cell. Its pointer
        // answer is discarded; the published boundary stays null.
        FindNearestVisibleSectionBoundary(
            static_cast<SceneryBoundaryLinks*>(manager), position, const_cast<float*>(&self->radius));
    }
    return true;
}

} // namespace nfs::world
