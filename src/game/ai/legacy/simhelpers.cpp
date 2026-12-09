#include "game/runtime/processor_classification.h"
#include "game/runtime/processor_calibration.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::ai {
}  // namespace nfs::ai



// Bodies of zSim.obj that have no file of their own yet.

// 0x006DD230, 312 bytes. cdecl, bare `ret`, no arguments, and the answer is
// left on the register stack.
//
// The body asks the processor who it is and answers with a number derived from
// whatever the vendor-specific probe left in the 64-bit counter at 0x00982918.
//
// Three steps:
//
//   1. Is CPUID there at all. The original toggles bit 21 of EFLAGS
//      (`pushf; pop; xor 0x200000; push; popf; pushf; pop; xor`) and compares
//      the difference against zero. Nothing changed means no CPUID, and the
//      answer is the float at 0x00890968 -- which is 0.0f.
//   2. Who the vendor is. `cpuid` with eax=0 leaves the first four characters
//      of the vendor string in ebx, and only those four are looked at:
//      'htuA' (0x68747541) and 'uneG' (0x756E6547) each run a probe --
//      0x006CAF90 with 0x32, then 0x006D9900 or 0x006D9850 -- while 'iryC'
//      (0x69727943) and anything else just write a kind into 0x00982910 and
//      clear the counter. The eax/ecx/edx halves of the cpuid answer are
//      stored into the frame and never read again.
//   3. What to answer, chosen by that kind through the six-entry jump table at
//      0x006DD368. Read out of the image, the table is
//
//        0 -> 0x006DD2ED   1 -> 0x006DD35F   2 -> 0x006DD2FB
//        3 -> 0x006DD330   4 -> 0x006DD330   5 -> 0x006DD357
//
//      and a kind above five takes the same arm as one. Arms 0, 1 and the
//      out-of-range arm answer 0.0f; arm 5 answers the float at 0x0089096C,
//      which is 1.0f; arms 2, 3 and 4 answer zero below the floor at
//      0x008AFFE8 (900.0f) and `(counter - 900) * scale` above it, with the
//      scale differing -- 0x008AFFE4 for arm 2, 0x008AFFE0 for arms 3 and 4.
//
// Arms 2 and 3 spell the same comparison with opposite branches: 0x006DD30B is
// `test ah,0x5` with `jp`, which is `!(x < y)`, and 0x006DD340 is the same mask
// with `jnp`, which is `x < y`. The value being compared comes out of `fild`
// and cannot be a NaN, so the two say the same thing.
//
// The return type is `long double` and not `float`. Two of the six arms end in
// `fmul` and `ret` with nothing in between, so what the caller gets is eighty
// bits wide; declaring the answer `float` would put an `fstps`/`flds` pair in
// front of every return and hand back a number the original never produced.
// The other four arms answer a value that was loaded from a float in the first
// place, where the wider type costs nothing.

namespace nfs::ai {
namespace {

template <class T>
T Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

unsigned LoadWordAt(unsigned address) {
    unsigned value;
    __builtin_memcpy(&value, reinterpret_cast<const void*>(address),
                     sizeof value);
    return value;
}

void StoreWordAt(unsigned address, unsigned value) {
    __builtin_memcpy(reinterpret_cast<void*>(address), &value, sizeof value);
}

// Bit 21 of EFLAGS is writable exactly where CPUID exists. The original does
// not put the flags back, and neither does this.
bool CpuidPresent() {
    unsigned before;
    unsigned after;
    __asm__ volatile(
        "pushfl\n\t"
        "popl %0\n\t"
        "movl %0,%1\n\t"
        "xorl $0x200000,%1\n\t"
        "pushl %1\n\t"
        "popfl\n\t"
        "pushfl\n\t"
        "popl %1"
        : "=&r"(before), "=&r"(after)
        :
        : "cc");
    return (before ^ after) != 0u;
}

// The first four characters of the vendor string, which is all the original
// compares.
unsigned VendorHead() {
    unsigned head;
    __asm__ volatile(
        "xorl %%eax,%%eax\n\t"
        "cpuid\n\t"
        "movl %%ebx,%0"
        : "=r"(head)
        :
        : "eax", "ebx", "ecx", "edx", "cc");
    return head;
}

constexpr auto kKind = NFS_DATA_LOCATION(bss_00982910);
constexpr auto kCounterLow = NFS_DATA_LOCATION(bss_00982918);
constexpr auto kCounterHigh = NFS_DATA_LOCATION(bss_00982918, 0x4);

constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);
constexpr auto kOne = NFS_DATA_LOCATION(sharedUnitAndBaseInterface);
constexpr unsigned kFloor = ::nfs::copy::at::rdata_008AFFE8;

// The shape arms 2, 3 and 4 share: zero below the floor, and the distance
// above it times a scale of the arm's own.
__attribute__((always_inline)) inline long double AboveFloor(unsigned scaleAddress) {
    long double result;
    asm volatile(
        "flds " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
        "fstp %%st(0)\n\t"
        "fildll " NFS_ASM_AT(bss_00982918, +0x0, 0x00982918) "\n\t"
        "fcoms " NFS_ASM_AT(rdata_008AFFE8, +0x0, 0x008affe8) "\n\t"
        "fnstsw %%ax\n\t"
        "testb $5, %%ah\n\t"
        "jnp 1f\n\t"
        "fsubs " NFS_ASM_AT(rdata_008AFFE8, +0x0, 0x008affe8) "\n\t"
        "fmuls %[scale]\n\t"
        "jmp 2f\n\t"
        "1: fstp %%st(0)\n\t"
        "flds " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
        "2:"
        : "=t"(result)
        : [scale] "m"(*reinterpret_cast<const float*>(scaleAddress))
        : "eax", "cc", "memory");
    return result;
}

}  // namespace

// 0x006DD230. cdecl, bare `ret`; the answer stays in st(0).
long double Measure_6dd230() {
    if (!CpuidPresent()) {
        return Global<const float>(NFS_LOCATION_ADDRESS(kZero));
    }

    const unsigned vendor = VendorHead();
    if (vendor == 0x68747541u) {
        ::nfs::runtime::ProcessorCalibration::Measure(0x32u);
        ::nfs::runtime::ProcessorClassification::ClassifyByFamily();
    } else if (vendor == 0x69727943u) {
        StoreWordAt(NFS_LOCATION_ADDRESS(kKind), 1u);
        StoreWordAt(NFS_LOCATION_ADDRESS(kCounterLow), 0u);
        StoreWordAt(NFS_LOCATION_ADDRESS(kCounterHigh), 0u);
    } else if (vendor == 0x756e6547u) {
        ::nfs::runtime::ProcessorCalibration::Measure(0x32u);
        ::nfs::runtime::ProcessorClassification::ClassifyByBrand();
    } else {
        StoreWordAt(NFS_LOCATION_ADDRESS(kKind), 5u);
        StoreWordAt(NFS_LOCATION_ADDRESS(kCounterLow), 0u);
        StoreWordAt(NFS_LOCATION_ADDRESS(kCounterHigh), 0u);
    }

    switch (LoadWordAt(NFS_LOCATION_ADDRESS(kKind))) {
        case 0u:
        case 1u:
            return Global<const float>(NFS_LOCATION_ADDRESS(kZero));
        case 2u:
            return AboveFloor(NFS_AT(rdata_008AFFE4));
        case 3u:
        case 4u:
            return AboveFloor(NFS_AT(rdata_008AFFE0));
        case 5u:
            return Global<const float>(NFS_LOCATION_ADDRESS(kOne));
        default:
            return Global<const float>(NFS_LOCATION_ADDRESS(kZero));
    }
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x006dd230, nfs::ai::Measure_6dd230);
NFS_DIAGNOSTIC_CODE(0x006dd230, nfs::ai::Measure_6dd230);
