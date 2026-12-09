#include "game/math/geometry/geometry_kernels.h"
#include "game/math/geometry/oriented_box.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
// Accepted general shape dispatcher; its algorithm is outside this operation.
bool NFS_THISCALL Collide_6ecab0(void*, void*);

namespace {
using Word = unsigned __attribute__((may_alias));

struct CentreDelta {
    long double x;
    long double y;
};

__attribute__((always_inline)) inline
CentreDelta CaptureCentreDelta(const volatile OrientedBox& first,
    const volatile OrientedBox& second, volatile float& roundedZ) {
    CentreDelta delta;
    // Native retains x/y wide, but rounds z once to float.
    asm volatile(
        "flds %[ax]\n\tfsubs %[bx]\n\t"
        "flds %[ay]\n\tfsubs %[by]\n\t"
        "flds %[az]\n\tfsubs %[bz]\n\tfstps %[z]"
        : "=u"(delta.x), "=t"(delta.y), [z] "=m"(roundedZ)
        : [ax] "m"(first.centre.x), [bx] "m"(second.centre.x),
          [ay] "m"(first.centre.y), [by] "m"(second.centre.y),
          [az] "m"(first.centre.z), [bz] "m"(second.centre.z)
        : "memory");
    return delta;
}

__attribute__((always_inline)) inline
long double Product32(const volatile float& first, const volatile float& second) {
    long double product;
    // Float operands enter an x87 product without a float intermediate result.
    asm volatile("flds %[first]\n\tfmuls %[second]"
        : "=t"(product) : [first] "m"(first), [second] "m"(second) : "memory");
    return product;
}

void CopyNormalWord(const volatile float& source, volatile float& destination) {
    const unsigned bits = *reinterpret_cast<const volatile Word*>(&source);
    *reinterpret_cast<volatile Word*>(&destination) = bits;
}

long double CentreProjection(const volatile BoxAxisRow& sourceAxis,
    volatile BoxAxisRow& normal, const volatile float& deltaZ,
    const CentreDelta& delta) {
    CopyNormalWord(sourceAxis.x, normal.x);
    CopyNormalWord(sourceAxis.y, normal.y);
    CopyNormalWord(sourceAxis.z, normal.z);
    const long double z = Product32(normal.z, deltaZ);
    // Native copies the fourth, uninterpreted word after forming the z term.
    const unsigned fourth = sourceAxis.unk_0c;
    normal.unk_0c = fourth;
    const long double y = static_cast<long double>(normal.y) * delta.y;
    const long double zy = z + y;
    const long double x = delta.x * static_cast<long double>(normal.x);
    return __builtin_fabsl(zy + x);
}

long double ProjectedRadius(const volatile BoxAxisRow& normal,
    const volatile BoxAxisRow& scaled, bool finalAxis) {
    // The final scaled row adds zx before y; the first two add yz before x.
    if (finalAxis) {
        const long double z = Product32(normal.z, scaled.z);
        const long double x = Product32(normal.x, scaled.x);
        const long double zx = z + x;
        const long double y = Product32(normal.y, scaled.y);
        return __builtin_fabsl(zx + y);
    }
    const long double y = Product32(normal.y, scaled.y);
    const long double z = Product32(normal.z, scaled.z);
    const long double yz = y + z;
    const long double x = Product32(normal.x, scaled.x);
    return __builtin_fabsl(yz + x);
}

unsigned short CompareFinalGap(long double gap, long double projection,
    volatile float& roundedProjection) {
    const volatile float& zero =
        *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero));
    unsigned short status;
    // FST32 publishes the last projection, but subtraction still uses ST0.
    // DE E9 is native left-minus-right; pin its direction independently of
    // the assembler's historical AT&T x87 subtraction spelling.
    asm volatile(
        "fsts %[rounded]\n\t.byte 0xde,0xe9\n\t"
        "fcomps %[zero]\n\tfnstsw %%ax"
        : "=a"(status), [rounded] "=m"(roundedProjection)
        : "t"(projection), "u"(gap), [zero] "m"(zero)
        : "st", "st(1)", "memory");
    return status;
}

// Six face-axis SAT, not the full cross-product-axis test. Each pass holds its
// centre difference and visits the source box's rows in native order 0,2,1.
__attribute__((noipa, force_align_arg_pointer))
bool NFS_THISCALL TestFaceAxes(OrientedBox* first, OrientedBox* second) {
    return geometry::BoxFaceAxesOverlap(
        {reinterpret_cast<const float*>(&first->centre), reinterpret_cast<const float*>(first->axes),
         reinterpret_cast<const float*>(first->scaledAxes), first->halfExtents},
        {reinterpret_cast<const float*>(&second->centre), reinterpret_cast<const float*>(second->axes),
         reinterpret_cast<const float*>(second->scaledAxes), second->halfExtents});
}
}  // namespace

// The only public raw boundary retains the early kind/argument capture and
// the general dispatcher's original one-word packet and tail continuation.
__attribute__((naked, noipa))
bool NFS_THISCALL OrientedBox::Overlaps(OrientedBox*, OrientedBox*) {
    asm volatile(
        "movb 0x94(%%ecx),%%al\n\tmov $1,%%dl\n\tcmp %%dl,%%al\n\t"
        "mov 4(%%esp),%%eax\n\tjne 1f\n\t"
        "cmp %%dl,0x94(%%eax)\n\tjne 1f\n\tjmp %P[test]\n"
        "1:\n\tmov %%eax,4(%%esp)\n\tjmp %P[fallback]"
        : : [test] "i"(&TestFaceAxes), [fallback] "i"(&Collide_6ecab0)
        : "eax", "ecx", "edx", "memory");
}
}  // namespace nfs::math

NFS_BIND_CODE(0x006f0ab0, nfs::math::OrientedBox::Overlaps);
NFS_DIAGNOSTIC_CODE(0x006f0ab0, nfs::math::OrientedBox::Overlaps);
