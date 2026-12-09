#include "game/sim/interface_index_storage.h"
#include "game/race/status/race_publication.h"
#include "game/race/parameters/race_parameters.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "game/ai/navigation/aiactiontraffic.h"
#include "game/ai/pursuit/aicopmanager.h"
#include "game/ai/pursuit/aivehiclepursuit.h"
#include "game/ai/vehicles/aivehicle.h"
#include "game/ai/vehicles/aivehicleworldcollision.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/ai/original_data/manager_publication.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
}  // namespace nfs::attrib


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl



// AIActionHeliPursuit_SearchForPerp, AIActionTraffic_OnBehaviorChange, AICopManager_CanPursueRacers and others, zAI.obj.

// Eleven more bodies out of the same two bands. What they have in common is
// the shape of the object rather than the job: a class whose sibling
// components are reached through 0x005D59F0, whose subjects hang off a ring
// whose sentinel is the word at +0xD4, and whose world is reached through the
// pair of globals 0x0092D884 and 0x0092D87C.
//
// That pair is worth naming once. The word at 0x0092D884 says whether the
// session is up; the object is what the word at 0x0092D87C points at, one
// dereference further in. The original does not guard on it: with the session
// down it puts zero in ecx and reads a table out of it all the same
// (`xor ecx,ecx` at 0x0042AD71 and 0x0042AF07, `mov edx,DWORD PTR [ecx]`
// right behind). That zero is PROVEN by a branch, which is the one kind GCC
// is entitled to fold away together with everything downstream of it, so it
// leaves through the barrier in core/opaque.h. The read stays where the
// original put it.

namespace nfs::ai {
namespace batcha2 {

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

// A sub-object that sits at a fixed distance from `this` -- the base classes
// of a multiply-inherited object, which the original reaches with `lea`.
inline void* Ahead(void* self, unsigned back) {
    return static_cast<unsigned char*>(self) - back;
}

// 0x005D59F0, ours (stl/sortedmap.cpp, SortedFindValue8) -- CodeAt.
// Thiscall, one stack argument, `ret 0x4`. The key is the address of a
// six-byte body that answers its own address: that is how a kind is named.
using FindValueFn = void* NFS_THISCALL(void* map, unsigned key);

inline void* Component(void* owner, unsigned key) {
    return ::nfs::Named<FindValueFn>(&::nfs::stl::SortedFindValue8)(At<void*>(owner, 0x4u), key);
}

// The session object, exactly as the original reaches it and with the same
// absence of a guard. See the note at the head of the file.
inline void* Session() {
    if (Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) == 0u) {
        return ::nfs::Opaque(static_cast<void*>(nullptr));
    }
    return *Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
}
using SlotObjectFn = void* NFS_THISCALL(void* self);
using SlotFlagFn = unsigned char NFS_THISCALL(void* self);
using SlotIntFn = int NFS_THISCALL(void* self);
using SlotAskObjectFn = unsigned char NFS_THISCALL(void* self, void* subject);
using SlotTakeObjectFn = void NFS_THISCALL(void* self, void* value);
using SlotTakeFloatFn = void NFS_THISCALL(void* self, float value);
using SlotTakeIntFn = void NFS_THISCALL(void* self, int value);
using SlotFillFn = void NFS_THISCALL(void* self, void* destination);

}  // namespace batcha2

using namespace batcha2;

// 0x00414FC0, 181 bytes, and it stands in seven vtable slots. Thiscall with
// one stack argument, `ret 0x4`.
//
// The same idea one class over, with four kinds instead of two and a
// forwarding tail. The kind word is read again before each comparison
// (0x00414FFE, 0x0041501E, 0x0041503E) rather than kept, which matters only
// if a lookup could rewrite it; it is written the way the original wrote it.
void NFS_THISCALL AIVehicle_OnBehaviorChange(void* self, void* event) {
    auto* const aivehicle = static_cast<::nfs::ai::AIVehicle*>(self);
    if (At<void*>(event, 0x0u) == Global<void*>(NFS_AT(bss_0092C5A0))) {
        aivehicle->field_dc =
            Component(aivehicle->field_34, CodeAddress(0x00404020u));
        aivehicle->field_d4 =
            Component(aivehicle->field_34, CodeAddress(0x00404010u));
    }
    if (At<void*>(event, 0x0u) == Global<void*>(NFS_AT(bss_0092C658))) {
        aivehicle->field_d8 =
            Component(aivehicle->field_34, CodeAddress(0x00404040u));
    }
    if (At<void*>(event, 0x0u) == Global<void*>(NFS_AT(bss_009261B8))) {
        aivehicle->field_e0 =
            Component(aivehicle->field_34, CodeAddress(0x00403f90u));
    }
    if (At<void*>(event, 0x0u) == Global<void*>(NFS_AT(bss_0092C5E0))) {
        aivehicle->field_d0 =
            Component(aivehicle->field_34, CodeAddress(0x004039c0u));
    }
    void* const sink = At<void*>(self, 0xb8u);
    if (sink != nullptr) {
        reinterpret_cast<SlotTakeObjectFn*>(VtableOf(sink)[3])(sink, event);
    }
}

// 0x00410D90, 141 bytes, slot 8 of vtable_008918D8. Thiscall with two stack
// arguments, `ret 0x8`, answers a word.
//
// Slot 3 of the base 0x24 bytes BEFORE `this` decides first: a clear answer
// there means one outright. Then the subject is asked twice over its own
// table, and if neither says yes, 0x00410D60 is asked -- stdcall with one
// stack argument, `ret 0x4`, and it never reads the ecx the original loads
// for it at 0x00410DCA.
//
// The tail compares the second argument with `this`. The `lea`, `neg`,
// `sbb`, `and` at 0x00410E06 is MSVC's way of writing "`this` unless
// `this - 0x5C` came out null", which for a real object is `this`; it is
// written out rather than simplified because that is what the original does.
int NFS_THISCALL Ask_410d90(void* self, void* subject, void* other) {
    void* const gate = Ahead(self, 0x24u);
    if (reinterpret_cast<SlotAskObjectFn*>(VtableOf(gate)[3])(gate, subject) ==
        0u) {
        return 1;
    }
    if (reinterpret_cast<SlotFlagFn*>(VtableOf(subject)[0x88u / 4u])(subject) ==
            0u &&
        reinterpret_cast<SlotFlagFn*>(VtableOf(subject)[0x5cu / 4u])(subject) ==
            0u &&
        static_cast<unsigned char>(AIVehiclePursuit::SubjectHasPursuitRole(subject)) == 0u) {
        return 1;
    }

    if (other != nullptr) {
        void* const known = NFS_OBJ(trafficManagerListener);
        if (known != nullptr && At<void*>(other, 0x4u) == At<void*>(known, 0x4u)) {
            return 0;
        }
    } else if (NFS_OBJ(trafficManagerListener) == nullptr) {
        return 0;
    }

    const unsigned shifted = reinterpret_cast<unsigned>(self) - 0x5cu;
    void* const base = shifted != 0u ? self : nullptr;
    return other != base ? 1 : 0;
}

// 0x00426C10, 114 bytes, slot 15 of vtable_008918D8. Thiscall with no stack
// argument, bare `ret`, answers a byte.
//
// Slot 1 of our own table, asked with a zero, gates everything; a clear
// answer is this body's answer, and it is the zero that slot already left in
// eax. Either of the words at +0x1C and +0x68 being set answers one.
//
// Otherwise the ring whose sentinel is the word at +0xD4 is walked. An entry
// that answers slot 0x1C is skipped; the rest are asked slot 0x14, but only
// while the counter at +0x40 is short of the one at +0x44, and then slot
// 0x15. Either yes ends the walk with one.
unsigned char NFS_THISCALL AnyOf_426c10(void* self) {
    using SlotAskFlagFn = unsigned char NFS_THISCALL(void* self, int value);

    if (reinterpret_cast<SlotAskFlagFn*>(VtableOf(self)[1])(self, 0) == 0u) {
        return 0u;
    }
    if (At<unsigned>(self, 0x1cu) != 0u || At<unsigned>(self, 0x68u) != 0u) {
        return 1u;
    }

    // self is the subobject at +0x54: this body is a slot of table
    // 0x00891900, which the destructor 0x00430AF0 stores there.
    auto* const cm = reinterpret_cast<AICopManager*>(
        static_cast<unsigned char*>(self) - 0x54);
    void* const sentinel = cm->field_128;
    void* node = At<void*>(sentinel, 0x0u);
    if (node != sentinel) {
        for (;;) {
            void* const entry = At<void*>(node, 0x8u);
            if (reinterpret_cast<SlotFlagFn*>(VtableOf(entry)[0x70u / 4u])(
                    entry) == 0u) {
                if (cm->field_94 < cm->field_98 &&
                    reinterpret_cast<SlotIntFn*>(VtableOf(entry)[0x50u / 4u])(
                        entry) != 0) {
                    return 1u;
                }
                if (reinterpret_cast<SlotFlagFn*>(VtableOf(entry)[0x54u / 4u])(
                        entry) != 0u) {
                    return 1u;
                }
            }
            node = At<void*>(node, 0x0u);
            if (node == cm->field_128) {
                break;
            }
        }
    }
    return 0u;
}

// 0x00426C90, 121 bytes, slot 19 of vtable_008918D8. Thiscall with no stack
// argument, bare `ret`, answers a byte.
//
// Three gates before any walk: the word at 0x0091E000 must hold an object,
// its word at +0x1968 must hold one too, and 0x005FACD0 -- thiscall with no
// stack argument, tail-jumping into 0x005DA0F0, so its answer is a word --
// must answer a positive number. `jle` at 0x00426CAD makes that a signed
// test.
//
// Then the ring at +0xD4 is walked, and the answer is one unless some entry's
// component of kind 0x004040E0 answers slot 0x16 with three.
unsigned char NFS_THISCALL AICopManager_CanPursueRacers(void* self) {
    // 0x005FACD0, thiscall with no stack argument -- CodeAt.

    void* const world = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
    if (world == nullptr) {
        return 0u;
    }
    void* const pool = At<void*>(world, 0x1968u);
    if (pool == nullptr) {
        return 0u;
    }
    if (static_cast<int>(reinterpret_cast<const ::nfs::race::RaceParameters*>(pool)->Count<0x5839fa1au>()) <= 0) {
        return 0u;
    }

    // self is the subobject at +0x54: this body is a slot of table
    // 0x00891900, which the destructor 0x00430AF0 stores there.
    auto* const cm = reinterpret_cast<AICopManager*>(
        static_cast<unsigned char*>(self) - 0x54);
    void* const sentinel = cm->field_128;
    void* node = At<void*>(sentinel, 0x0u);
    if (node != sentinel) {
        for (;;) {
            void* const entry = At<void*>(node, 0x8u);
            void* const holder =
                reinterpret_cast<SlotObjectFn*>(VtableOf(entry)[2])(entry);
            void* const owner = At<void*>(holder, 0x1cu);
            if (owner != nullptr) {
                void* const part = Component(owner, CodeAddress(0x004040e0u));
                if (part != nullptr &&
                    reinterpret_cast<SlotIntFn*>(VtableOf(part)[0x58u / 4u])(
                        part) == 3) {
                    return 0u;
                }
            }
            node = At<void*>(node, 0x0u);
            if (node == cm->field_128) {
                break;
            }
        }
    }
    return 1u;
}

// 0x0042AB40, 51 bytes, slot 228 of vtable_00891990. Thiscall with one stack
// argument -- a float -- and `ret 0x4`.
//
// The step goes three ways: to 0x004292A0 (thiscall, one stack argument,
// `ret 0x4`, and it reads the word as a float at 0x004292F5), into the
// running total at +0xB0, and on to slot 2 of the object at +0xB8 when there
// is one. The sum is computed at full width and the store into the field is
// what narrows it.
void NFS_THISCALL Accumulate_42ab40(void* self, float step) {
    // Preserve the full incoming float word at the raw elapsed boundary.
    using SlotStepFn = void NFS_THISCALL(void* self, float step);

    unsigned stepWord;
    asm volatile("movl %[elapsed], %[word]"
                 : [word] "=r"(stepWord)
                 : [elapsed] "m"(step)
                 : "memory");
    AIVehicle::Update(static_cast<AIVehicle*>(self), stepWord);
    At<float>(self, 0xb0u) =
        static_cast<float>(static_cast<long double>(step) +
                           At<float>(self, 0xb0u));
    void* const sink = At<void*>(self, 0xb8u);
    if (sink == nullptr) {
        return;
    }
    reinterpret_cast<SlotStepFn*>(VtableOf(sink)[2])(sink, step);
}

// 0x0042B7C0, 87 bytes. Stdcall with six stack arguments, `ret 0x18`: ecx is
// never read.
//
// The second argument is a vector -- begin at +0x04, end at +0x08 -- and the
// first indexes into it. An empty vector counts as zero entries, and the
// original goes on to index it anyway when the index is negative, which is
// why the pointer leaves through the barrier: the null is proven by the
// branch above it, and without the barrier the compiler is free to take the
// whole arm away.
//
// The entry that comes out is told four things over its own table, in this
// order: slot 0x14 takes the fourth argument, slot 0x10 the third, slot 0x0C
// the sixth, slot 0x12 the fifth.
void NFS_STDCALL Drive_42b7c0(int index, void* list, void* third, void* fourth,
                              void* fifth, void* sixth) {
    void** const begin = At<void**>(list, 0x4u);
    int count = 0;
    if (begin != nullptr) {
        count = static_cast<int>(
            (static_cast<unsigned char*>(At<void*>(list, 0x8u)) -
             reinterpret_cast<unsigned char*>(begin))) /
                4;
    }
    if (index >= count) {
        return;
    }
    void* const entry = ::nfs::Opaque(begin)[index];
    reinterpret_cast<SlotTakeObjectFn*>(VtableOf(entry)[0x50u / 4u])(entry,
                                                                    fourth);
    reinterpret_cast<SlotTakeObjectFn*>(VtableOf(entry)[0x40u / 4u])(entry,
                                                                    third);
    reinterpret_cast<SlotTakeObjectFn*>(VtableOf(entry)[0x30u / 4u])(entry,
                                                                    sixth);
    reinterpret_cast<SlotTakeObjectFn*>(VtableOf(entry)[0x48u / 4u])(entry,
                                                                    fifth);
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00414fc0, nfs::ai::AIVehicle_OnBehaviorChange);
NFS_DIAGNOSTIC_CODE(0x00414fc0, nfs::ai::AIVehicle_OnBehaviorChange);
NFS_BIND_CODE(0x00416380, nfs::ai::AIVehicle_OnBehaviorChange);
NFS_DIAGNOSTIC_CODE(0x00416380, nfs::ai::AIVehicle_OnBehaviorChange);
NFS_BIND_CODE(0x00410d90, nfs::ai::Ask_410d90);
NFS_DIAGNOSTIC_CODE(0x00410d90, nfs::ai::Ask_410d90);
NFS_BIND_CODE(0x00426c10, nfs::ai::AnyOf_426c10);
NFS_DIAGNOSTIC_CODE(0x00426c10, nfs::ai::AnyOf_426c10);
NFS_BIND_CODE(0x00426c90, nfs::ai::AICopManager_CanPursueRacers);
NFS_DIAGNOSTIC_CODE(0x00426c90, nfs::ai::AICopManager_CanPursueRacers);
NFS_BIND_CODE(0x0042ab40, nfs::ai::Accumulate_42ab40);
NFS_DIAGNOSTIC_CODE(0x0042ab40, nfs::ai::Accumulate_42ab40);
NFS_BIND_CODE(0x0042b7c0, nfs::ai::Drive_42b7c0);
NFS_DIAGNOSTIC_CODE(0x0042b7c0, nfs::ai::Drive_42b7c0);
