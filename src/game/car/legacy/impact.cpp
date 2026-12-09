#include "game/car/damage/damagevehicle.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/car/original_data/objects.h"

namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
using FindInterface = void* NFS_THISCALL(void*, unsigned);
unsigned Read(const volatile void* base, unsigned offset) {
    return *reinterpret_cast<const volatile Word*>(
        static_cast<const volatile unsigned char*>(base) + offset);
}

// Native slot +4 enters with the table in EAX and returns a full word.
unsigned OtherKind(void*) __attribute__((naked, noipa));
unsigned OtherKind(void*) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t"
                 ".cfi_offset 5,-8\n\tmov %%esp,%%ebp\n\t"
                 ".cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tmov 8(%%ebp),%%ecx\n\t"
                 "mov (%%ecx),%%eax\n\tcall *4(%%eax)\n\t"
                 "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : : "memory");
}

// Slot +34 may define AL only. Its native incoming EAX is the found
// record, while ECX is that record's interface at +8 and EDX is its table.
unsigned CanPassImpact(void*) __attribute__((naked, noipa));
unsigned CanPassImpact(void*) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t"
                 ".cfi_offset 5,-8\n\tmov %%esp,%%ebp\n\t"
                 ".cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tmov 8(%%ebp),%%eax\n\t"
                 "lea 8(%%eax),%%ecx\n\tmov (%%ecx),%%edx\n\t"
                 "call *0x34(%%edx)\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t"
                 ".cfi_def_cfa 4,4\n\tret" : : : "memory");
}

// Keep the callback's wide ST0 and physical EAX together. Ordered FCOMP
// consumes ST0; FNSTSW changes AX only, including on a dropped impact.
unsigned SpeedStatus(void*) __attribute__((naked, noipa));
unsigned SpeedStatus(void*) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t"
                 ".cfi_offset 5,-8\n\tmov %%esp,%%ebp\n\t"
                 ".cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tmov 8(%%ebp),%%ecx\n\t"
                 "mov (%%ecx),%%eax\n\tcall *0x2c(%%eax)\n\t"
                 "fcomps " NFS_ASM_AT(rdata_008AAC54, +0x0, 0x008aac54) "\n\tfnstsw %%ax\n\t"
                 "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : : "memory");
}
}  // namespace

// 0x0069CA30, 154 bytes. The full word is physical return transport;
// only the kind and the two native gate tests have semantic meaning.
unsigned NFS_THISCALL Impact_69ca30(void* self, volatile unsigned a,
        volatile unsigned b, volatile unsigned c, volatile unsigned d,
        volatile unsigned e, void* other) {
    if (other != nullptr && OtherKind(other) == 2) {
        void* const found = ::nfs::Named<FindInterface>(
            &::nfs::stl::SortedFindValue8)(reinterpret_cast<void*>(Read(other, 4)),
                                        CodeAddress(0x00622540u));
        if (found == nullptr) {
            return reinterpret_cast<unsigned>(found);
        }
        if ((CanPassImpact(found) & 0xffu) == 0) {
            const unsigned status = SpeedStatus(static_cast<unsigned char*>(found) + 8);
            if ((status & 0x4100u) != 0) {
                return status;
            }
        }
    }
    // Load the original five homes only after all filter callbacks. The
    // sixth word remains the receiver held before those callbacks.
    const unsigned heldE = e;
    const unsigned heldD = d;
    const unsigned heldC = c;
    const unsigned heldB = b;
    const unsigned heldA = a;
    return DamageVehicle::OnImpactEntry(static_cast<DamageVehicle*>(self),
        heldA, heldB, heldC, heldD, heldE, other);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0069ca30, nfs::car::Impact_69ca30);
NFS_DIAGNOSTIC_CODE(0x0069ca30, nfs::car::Impact_69ca30);
