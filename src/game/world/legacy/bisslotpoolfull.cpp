#include "game/world/vehicles/vehicle_chunk_publication.h"
#include "game/car/parts/carpart.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "platform/win32/collidewatch.h"
#include "core/original_data/shared/objects.h"

namespace nfs::b17 {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

}  // namespace

}  // namespace nfs::b17


namespace nfs::math {

// ========================================================== math ====

using nfs::b17::At;
using nfs::b17::Global;

}  // namespace nfs::math

namespace nfs::stl {

// =========================================================== stl ====

using nfs::b17::At;
using nfs::b17::Global;

}  // namespace nfs::stl

namespace nfs::world {

// ======================================================= unknown ====

using nfs::b17::At;
using nfs::b17::Global;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

// 0x0045F140. `sub; neg; sbb eax,eax; inc eax` -- the answer is 1 on EQUAL.
int bIsSlotPoolFull(const void* self) {
    return At<int>(self, 0x18) == At<int>(self, 0x2c) ? 1 : 0;
}

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;
using nfs::b17::Global;

using nfs::b17::At;

using nfs::b17::At;

// 0x0074D0D0, 6 callers. Byte for byte 0x0074D070 with one constant
// changed. Kept as a separate body rather than a shared helper: `make twins`
// judges groups by bytes, and two names that read the same at the call site
// are easier to check than one name with a parameter.
void* NFS_THISCALL Lookup10c98090_74d0d0(const void* self) {
    const unsigned short slot = static_cast<unsigned short>(static_cast<const ::nfs::car::CarPart*>(self)->field_a);
    if (slot == 0xffffu) {
        return nullptr;
    }

    void* const owner = ::nfs::world::VehiclePartRegistry().registry;
    const short* const list =
        reinterpret_cast<const short*>(At<char*>(owner, 0x14) + slot * 2u);
    const int count = list[0];
    if (count <= 0) {
        return nullptr;
    }

    char* const records = At<char*>(owner, 0x1c);
    for (int index = 0; index < count; ++index) {
        char* const entry = records + list[index + 1] * 8;
        if (At<unsigned>(entry, 0) == 0x10c98090u) {
            if (entry == nullptr) {
                return nullptr;
            }
            return At<void*>(entry, 4);
        }
    }
    return nullptr;
}

// 0x0077A740, 6 callers, 12 call sites. thiscall: four plain `ret`s, no stack
// arguments, and [ecx+0x10] read before ecx is written.
//
// One step of an iterator over a list of blocks. This is transcribed rather
// than understood as a whole: the field names below say where the values live,
// not what they mean.
//
// It RETURNS the element, and every one of the twelve call sites uses it the
// same way: `cmp eax,ebx` against a zeroed ebx, then `mov ecx,[eax]`. The
// value is not the field: the fast arm returns the pointer it had BEFORE the
// step (`mov eax,[ecx+0xc]` comes before `[ecx+0xc]` is advanced), and the
// exhausted arms return the zero from `33 c0` at the top -- the same zero they
// store into +0xC and +0x10.
//
// Two more things are easy to get wrong and both are copied literally. The
// head of the outer list is reached through TWO loads (`mov edx,[ecx+4]` then
// `mov edx,[edx]`), and it is re-read inside the walk on every turn rather
// than cached.
void* NFS_THISCALL WGridNode_iterator_GetIndPtr([[maybe_unused]] void* self) {
    // Keep the original true argument words, physical frame, per-use reads,
    // publication order and natural register replies at every existing call.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "mov dl,BYTE PTR [ecx+0x10]\n\t"  // 0x0077A740
        "xor eax,eax\n\t"  // 0x0077A743
        "cmp dl,al\n\t"  // 0x0077A745
        "jne L_provider_0077a74a_%=\n\t"  // 0x0077A747
        "ret\n\t"  // 0x0077A749
        "L_provider_0077a74a_%=:\n\t"
        "cmp BYTE PTR [ecx+0x11],al\n\t"  // 0x0077A74A
        "push esi\n\t"  // 0x0077A74D
        "jne L_provider_0077a76a_%=\n\t"  // 0x0077A74E
        "mov edx,DWORD PTR [ecx+0x8]\n\t"  // 0x0077A750
        "cmp edx,eax\n\t"  // 0x0077A753
        "jle L_provider_0077a76a_%=\n\t"  // 0x0077A755
        "mov eax,DWORD PTR [ecx+0xc]\n\t"  // 0x0077A757
        "lea esi,[eax+0x4]\n\t"  // 0x0077A75A
        "dec edx\n\t"  // 0x0077A75D
        "mov DWORD PTR [ecx+0xc],esi\n\t"  // 0x0077A75E
        "mov DWORD PTR [ecx+0x8],edx\n\t"  // 0x0077A761
        "mov BYTE PTR [ecx+0x10],0x1\n\t"  // 0x0077A764
        "pop esi\n\t"  // 0x0077A768
        "ret\n\t"  // 0x0077A769
        "L_provider_0077a76a_%=:\n\t"
        "mov edx,DWORD PTR [ecx+0x4]\n\t"  // 0x0077A76A
        "cmp DWORD PTR [edx],eax\n\t"  // 0x0077A76D
        "je L_provider_0077a7bc_%=\n\t"  // 0x0077A76F
        "mov esi,DWORD PTR [ecx+0x14]\n\t"  // 0x0077A771
        "mov BYTE PTR [ecx+0x11],0x1\n\t"  // 0x0077A774
        "mov edx,DWORD PTR [edx]\n\t"  // 0x0077A778
        "push edi\n\t"  // 0x0077A77A
        "cmp esi,DWORD PTR [edx+0x4]\n\t"  // 0x0077A77B
        "je L_provider_0077a79f_%=\n\t"  // 0x0077A77E
        "L_provider_0077a780_%=:\n\t"
        "mov edx,DWORD PTR [ecx+0x14]\n\t"  // 0x0077A780
        "mov edx,DWORD PTR [edx+0xc]\n\t"  // 0x0077A783
        "cmp edx,DWORD PTR [ecx]\n\t"  // 0x0077A786
        "je L_provider_0077a79f_%=\n\t"  // 0x0077A788
        "mov edx,DWORD PTR [ecx+0x14]\n\t"  // 0x0077A78A
        "mov edx,DWORD PTR [edx]\n\t"  // 0x0077A78D
        "mov DWORD PTR [ecx+0x14],edx\n\t"  // 0x0077A78F
        "mov edx,DWORD PTR [ecx+0x4]\n\t"  // 0x0077A792
        "mov edx,DWORD PTR [edx]\n\t"  // 0x0077A795
        "mov esi,DWORD PTR [ecx+0x14]\n\t"  // 0x0077A797
        "cmp esi,DWORD PTR [edx+0x4]\n\t"  // 0x0077A79A
        "jne L_provider_0077a780_%=\n\t"  // 0x0077A79D
        "L_provider_0077a79f_%=:\n\t"
        "mov esi,DWORD PTR [ecx+0x4]\n\t"  // 0x0077A79F
        "mov esi,DWORD PTR [esi]\n\t"  // 0x0077A7A2
        "mov edi,DWORD PTR [esi+0x4]\n\t"  // 0x0077A7A4
        "mov edx,DWORD PTR [ecx+0x14]\n\t"  // 0x0077A7A7
        "cmp edx,edi\n\t"  // 0x0077A7AA
        "pop edi\n\t"  // 0x0077A7AC
        "je L_provider_0077a7bc_%=\n\t"  // 0x0077A7AD
        "lea eax,[edx+0x8]\n\t"  // 0x0077A7AF
        "mov DWORD PTR [ecx+0xc],eax\n\t"  // 0x0077A7B2
        "mov edx,DWORD PTR [edx]\n\t"  // 0x0077A7B5
        "mov DWORD PTR [ecx+0x14],edx\n\t"  // 0x0077A7B7
        "pop esi\n\t"  // 0x0077A7BA
        "ret\n\t"  // 0x0077A7BB
        "L_provider_0077a7bc_%=:\n\t"
        "mov DWORD PTR [ecx+0xc],eax\n\t"  // 0x0077A7BC
        "mov BYTE PTR [ecx+0x10],al\n\t"  // 0x0077A7BF
        "pop esi\n\t"  // 0x0077A7C2
        "ret\n\t"  // 0x0077A7C3
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

}  // namespace nfs::world

NFS_BIND_CODE(0x0045f140, nfs::world::bIsSlotPoolFull);
NFS_DIAGNOSTIC_CODE(0x0045f140, nfs::world::bIsSlotPoolFull);
NFS_BIND_CODE(0x0074d0d0, nfs::world::Lookup10c98090_74d0d0);
NFS_DIAGNOSTIC_CODE(0x0074d0d0, nfs::world::Lookup10c98090_74d0d0);
NFS_BIND_CODE(0x0077a740, nfs::world::WGridNode_iterator_GetIndPtr);
NFS_DIAGNOSTIC_CODE(0x0077a740, nfs::world::WGridNode_iterator_GetIndPtr);
