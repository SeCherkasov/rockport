#include "game/world/roads/wroadnav.h"

#include "core/hook.h"

namespace nfs::world {
namespace {
struct PointPlacement {
    WRoadNav* navigator;
    volatile unsigned* arguments;
    unsigned point;
    unsigned heading;
};
static_assert(offsetof(PointPlacement, arguments) == 4);
static_assert(offsetof(PointPlacement, point) == 8);
static_assert(offsetof(PointPlacement, heading) == 12);
static_assert(offsetof(WRoadNav, position) == 0x98);

// The accepted road search writes through the caller's fourth argument cell.
// Its scale input is held before the point and heading words are captured.
int FindRoadLink(PointPlacement& placement, unsigned searchScale) {
    using Find = int NFS_THISCALL(void*, unsigned, unsigned, unsigned,
                                  void*, unsigned*);
    return CodeAt<Find>(0x00785a00u)(placement.navigator, placement.point,
        placement.heading, searchScale, placement.navigator->position,
        const_cast<unsigned*>(&placement.arguments[3]));
}

// SeatOnLink's established raw boundary has a semantic void API. This caller
// also forwards its complete physical EAX; do not invent an integer Named API.
__attribute__((noipa, force_align_arg_pointer)) int ApplyPointPlacement(
        const PointPlacement& placement, int link) {
    int reply;
    asm volatile(
        "movl 4(%%esi),%%edx\n\tmovl 8(%%edx),%%eax\n\t"
        "movl 12(%%edx),%%edx\n\tpushl %%eax\n\t"
        "pushl 12(%%esi)\n\tpushl 8(%%esi)\n\tpushl %%edx\n\t"
        "pushl %%ebx\n\tmovl (%%esi),%%ecx\n\t"
        "call " NFS_ASM_CODE(7830832)
        : "=a"(reply)
        : "S"(&placement), "b"(link)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return reply;
}
}  // namespace

int WRoadNav::InitializePointArguments(WRoadNav* navigator,
                                      volatile unsigned* arguments) {
    const unsigned searchScale = arguments[3];
    const unsigned point = arguments[0];
    const unsigned heading = arguments[1];
    PointPlacement placement{navigator, arguments, point, heading};
    const int link = FindRoadLink(placement, searchScale);
    if (link == -1) {
        // Native misses invalidate only the link index and the seated flag.
        auto* const fields = static_cast<volatile WRoadNav*>(navigator);
        fields->segmentIndex = 0;
        fields->field_50 = 0;
        return 0;
    }
    // Keep point/heading held across search, but read keepSeat and the updated
    // scale from the original third/fourth cells immediately before seating.
    return ApplyPointPlacement(placement, link);
}

int NFS_THISCALL WRoadNav::InitializeAtPoint(WRoadNav*, unsigned, unsigned,
                                           unsigned, unsigned) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[initialize]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $16"
        : : [initialize] "i"(&InitializePointArguments) : "memory");
}
}  // namespace nfs::world

NFS_BIND_CODE(0x007862d0, nfs::world::WRoadNav::InitializeAtPoint);
NFS_DIAGNOSTIC_CODE(0x007862d0, nfs::world::WRoadNav::InitializeAtPoint);
