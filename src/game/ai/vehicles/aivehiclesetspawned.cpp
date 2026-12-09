#include "game/sim/cinematic_storage.h"
#include "game/math/scalar/turn_units.h"
#include "game/sim/registered_interface.h"
#include "game/sim/clock.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/ai/vehicles/aivehicle.h"
#include "game/ai/navigation/arc_path_integration.h"
#include "game/ai/vehicles/aivehicleworldcollision.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/ai/original_data/manager_publication.h"

namespace nfs::math {
long double TableAngleScrubbed(float first, float second);;
using TableAngleScrubbedFn = long double(float first, float second);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::sweep04 {
}  // namespace nfs::sweep04



// Retained vehicle helpers, zAI.obj.

namespace nfs::ai {
namespace batcha3 {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline void* const* VtableOf(void* self) {
    return *reinterpret_cast<void* const* const*>(self);
}

inline unsigned char* Byte(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// A base class embedded at a fixed distance before `this`, which the original
// reaches with `lea ecx,[esi-N]`.
inline void* Behind(void* self, unsigned back) {
    return static_cast<unsigned char*>(self) - back;
}

// 0x005D59F0, ours (stl/sortedmap.cpp, SortedFindValue8) -- CodeAt. Thiscall,
// one stack argument, `ret 0x4`.
using FindValueFn = void* NFS_THISCALL(void* map, unsigned key);

inline void* Component(void* owner, unsigned key) {
    return ::nfs::Named<FindValueFn>(&::nfs::stl::SortedFindValue8)(At<void*>(owner, 0x4u), key);
}

using SlotVoidFn = void NFS_THISCALL(void* self);
using SlotObjectFn = void* NFS_THISCALL(void* self);
using SlotFlagFn = unsigned char NFS_THISCALL(void* self);
using SlotIntFn = int NFS_THISCALL(void* self);
using SlotFloatFn = float NFS_THISCALL(void* self);
using SlotAskObjectFn = unsigned char NFS_THISCALL(void* self, void* subject);
using SlotTakeObjectFn = void NFS_THISCALL(void* self, void* value);
using SlotTakeFloatFn = void NFS_THISCALL(void* self, float value);
using SlotTakeIntFn = void NFS_THISCALL(void* self, int value);
using SlotFillFn = void NFS_THISCALL(void* self, void* destination);
using SlotMapFn = void* NFS_THISCALL(void* self, void* source);

}  // namespace batcha3

using namespace batcha3;

// 0x00410800, 183 bytes. Thiscall with two stack arguments, `ret 0x8`,
// answers a word.
//
// Slot 3 of the base embedded at `this - 0x18` decides first: a clear answer
// there is one outright. After that the second argument is compared with
// `this`, and the comparison is written the long way MSVC writes it --
// `lea`, `neg`, `sbb`, `and` at 0x0041081A, which for a real object yields
// `this` and is kept because that is what the original computes.
//
// The two branches ask different things. When the second argument IS this
// object, the subject answers for itself over slots 0x22 and 0x17. When it is
// not, the pair of globals 0x009885C8 and 0x0092C67C decide, with 0x00401F50
// -- cdecl, two stack arguments, bare `ret` -- between them.
//
// The read of 0x0091E00C at 0x004108A8 is dead: the word lands in eax and the
// very next instruction overwrites it with one. Neither it nor the comparison
// above it changes the answer, and neither is reproduced.
int NFS_THISCALL Ask_410800(void* self, void* subject, void* other) {
    // 0x00401F50, cdecl, two stack arguments, bare `ret` -- CodeAt.

    void* const gate = Behind(self, 0x18u);
    if (reinterpret_cast<SlotAskObjectFn*>(VtableOf(gate)[3])(gate, subject) ==
        0u) {
        return 1;
    }

    const unsigned shifted = reinterpret_cast<unsigned>(self) - 0x50u;
    void* const base = shifted != 0u ? self : nullptr;

    if (other == base) {
        if (reinterpret_cast<SlotFlagFn*>(VtableOf(subject)[0x88u / 4u])(
                subject) != 0u) {
            return 0;
        }
        if (reinterpret_cast<SlotFlagFn*>(VtableOf(subject)[0x5cu / 4u])(
                subject) == 0u) {
            return 1;
        }
        return 0;
    }

    if (other != nullptr) {
        void* const known = Global<void*>(::nfs::sim::CinematicDirectorAddress());
        if (known != nullptr &&
            At<void*>(other, 0x4u) == At<void*>(known, 0x4u)) {
            return 1;
        }
    } else if (Global<void*>(::nfs::sim::CinematicDirectorAddress()) == nullptr) {
        return 1;
    }

    if (::nfs::sim::RegisteredInterface::SharesRegistry(
            other, NFS_OBJ(copManagerPursuitFace)) != 0u) {
        return reinterpret_cast<SlotFlagFn*>(VtableOf(subject)[0x88u / 4u])(
                   subject) == 0u
                   ? 1
                   : 0;
    }

    // The three arms behind 0x0041089B -- the word at 0x0091E000 absent, the
    // second argument equal to it, and the dead read of 0x0091E00C -- all
    // arrive at the same `mov eax,0x1`, so the answer here is one whatever
    // they say.
    return 1;
}

// 0x00410C50, 87 bytes. Cdecl with six stack arguments, bare `ret`.
//
// One angle and one forwarding call. 0x005CB5D0 -- cdecl, two stack
// arguments -- ends on `fmul` and its answer therefore stays at full width;
// the `fmul` against 0x00890510 (6.2831855, a full turn) here works on that
// wide value, and the only narrowing is the store into the argument slot at
// 0x00410C96.
//
// The seven arguments 0x0040B1B0 is given come out of the frame in an order
// the original spells with six pushes and a `lea`: the third is the pair of
// words at +0x20 of the third argument, the sixth is the word at +0x04 of the
// fifth. The physical incoming third word and reserved scratch word are
// written in their original order before the angle call.
__attribute__((naked)) void Forward_410c50(float first, void* second, void* third, void* fourth,
                    void* fifth, void* sixth) {
    asm volatile(
        ".intel_syntax noprefix\n"
        "    push ecx\n"
        "    mov eax,DWORD PTR [esp+0x10]\n"
        "    mov ecx,DWORD PTR [eax+0x28]\n"
        "    mov edx,DWORD PTR [eax+0x20]\n"
        "    push esi\n"
        "    lea esi,[eax+0x20]\n"
        "    mov eax,ecx\n"
        "    mov DWORD PTR [esp+0x14],ecx\n"
        "    push eax\n"
        "    mov ecx,edx\n"
        "    push ecx\n"
        "    mov DWORD PTR [esp+0xc],edx\n"
        "    call " NFS_ASM_CODE(6075856) "\n"
        "    fmul DWORD PTR nfs_math_turn_units\n"
        "    mov edx,DWORD PTR [esp+0x28]\n"
        "    mov eax,DWORD PTR [esp+0x24]\n"
        "    mov ecx,DWORD PTR [eax+0x4]\n"
        "    mov eax,DWORD PTR [esp+0x18]\n"
        "    add esp,0x8\n"
        "    push edx\n"
        "    mov edx,DWORD PTR [esp+0x1c]\n"
        "    push ecx\n"
        "    push edx\n"
        "    push ecx\n"
        "    mov ecx,DWORD PTR [esp+0x1c]\n"
        "    fstp DWORD PTR [esp]\n"
        "    push esi\n"
        "    push eax\n"
        "    push ecx\n"
        "    call %c[arc]\n"
        "    add esp,0x1c\n"
        "    pop esi\n"
        "    pop ecx\n"
        "    ret\n"
        ".att_syntax prefix\n"
        : : [arc] "i"(&ArcPathIntegration::Integrate));
}


}  // namespace nfs::ai

NFS_BIND_CODE(0x00410800, nfs::ai::Ask_410800);
NFS_DIAGNOSTIC_CODE(0x00410800, nfs::ai::Ask_410800);
NFS_BIND_CODE(0x00410c50, nfs::ai::Forward_410c50);
NFS_DIAGNOSTIC_CODE(0x00410c50, nfs::ai::Forward_410c50);
