#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {

namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

}  // namespace

// 0x00409CE0. The sign of the argument as a number: nothing for zero, the
// constant at ds:0x0089096C for anything greater, and the one at ds:0x00890DA8
// otherwise. Every answer comes out of a four-byte cell, so all three are
// narrow.
__attribute__((naked)) float NFS_STDCALL SignOf(float value) {
    asm volatile(
        "flds " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"  // 0x00890968
        "flds 4(%esp)\n\tfucompp\n\tfnstsw %ax\n\ttestb $68,%ah\n\tjp 1f\n\t"
        "flds " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\tret $4\n\t"
        "1: flds 4(%esp)\n\tfcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
        "fnstsw %ax\n\ttestb $65,%ah\n\tjne 2f\n\t"
        "flds " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\tret $4\n\t"  // 0x0089096C
        "2: flds " NFS_ASM_AT(earlySharedFloatNegativeOne, +0x0, 0x00890da8) "\n\tret $4"  // 0x00890DA8
    );
}

// 0x004329F0. Two vectors laid at +0x34 and +0x40.
void NFS_THISCALL SetVectorPair(void* self, const void* first,
                                const void* second) {
    for (unsigned offset = 0; offset < 0xcu; offset += 4) {
        At<unsigned>(self, 0x34u + offset) = At<unsigned>(first, offset);
    }
    for (unsigned offset = 0; offset < 0xcu; offset += 4) {
        At<unsigned>(self, 0x40u + offset) = At<unsigned>(second, offset);
    }
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00409ce0, nfs::ai::SignOf);
NFS_DIAGNOSTIC_CODE(0x00409ce0, nfs::ai::SignOf);
NFS_BIND_CODE(0x004329f0, nfs::ai::SetVectorPair);
NFS_DIAGNOSTIC_CODE(0x004329f0, nfs::ai::SetVectorPair);
