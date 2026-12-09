#include "game/frontend/widgets/dragtachometer.h"
#include "game/memory/pools/pooled_list_nodes.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sim { struct RegisteredInterface; }
namespace nfs::frontend {
void ElementOrigin_514fd0(void* element, float* across, float* down);
void* SelectByName(const char* name, const void* key);
void* SelectNodeOfKind1_5251a0(const char* screen, const void* key);
void* SelectNodeOfKind2_5251e0(const char* screen, const void* key);
}  // namespace nfs::frontend
namespace nfs::stl {
void* NFS_THISCALL SortedInsert8(void* self, unsigned key, const void* value);
}  // namespace nfs::stl
namespace nfs::str {
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str
namespace nfs::sweep22 {
void* NFS_THISCALL ExpandRecord_58bbd0(void* self, unsigned key);
}  // namespace nfs::sweep22



// Construct, zFe2.obj.

// 0x005A0EF0, 817 bytes. thiscall -- `this` in ecx (`mov esi,ecx` at
// 0x005A0F0D, before anything is written), `ret 0xC` so three stack words, and
// `this` comes back in eax (`mov eax,esi` at 0x005A120F).
//
// The constructor of the rev-counter part of the HUD. Its only caller is the
// factory at 0x005A6600, which takes 0x70 bytes and calls here at 0x005A6C5E
// with three words -- the same shape it uses for 0x0059FC80 next door.
//
// Subsystem: frontend. Chosen by substance, not by a routing verdict. Every
// name this body resolves is a screen element ('RPM_fill', 'TAC_Lines_7500',
// '3rdPersonNeedle', '3rdPersonGear'), the three lookups it uses are
// 0x005251A0 and 0x005251E0 from frontend/screenselect.cpp and 0x00524850
// from frontend/nodewalk.cpp, and the one thing it computes -- the anchor
// point of the needle -- comes from 0x00514FD0, which is
// nfs::frontend::ElementOrigin_514fd0. The counter-consideration is that its
// three nearest siblings by shape (0x0059E7F0, 0x0059E9D0, 0x0059EE10) sit in
// unknown/, having been left there for want of two independent witnesses; the
// witnesses above are about what the body does, and they all say frontend.
//
// The third stack argument is never read. `ret 0xC` says three words and the
// body touches only [esp+0x18] and [esp+0x24] of the incoming frame -- the
// second and the first. It is declared so that the word count is the
// original's, and left unnamed.
//
// Layout, as it is written:
//
//   +0x0000  the vtable, twice -- 0x008A1E80 first and 0x008A261C once both
//            sub-objects are alive, which is MSVC's base-then-derived order
//   +0x0008  a circular list, empty: both links point at +0x08 itself
//   +0x0010  the screen name, the one every lookup below starts from
//   +0x0018  2
//   +0x001C  three cleared words, then a cleared byte at +0x28
//   +0x0030  an eight-byte sub-object -- its own vtable and the container --
//            whose vtable is written three times (0x00890970, 0x008A02CC,
//            0x008A2630) for the same reason as above
//   +0x0038  a second one, the same way (0x00890970, 0x008A02F4, 0x008A2618)
//   +0x0040  '3rdPersonNeedle'     +0x004C  'TAC_Lines_7500'
//   +0x0048  'RPM_Redline'         +0x0050  '3rdPersonGear'
//   +0x0054  three cleared words, then 1 at +0x60 and cleared bytes at
//            +0x64 and +0x66
//   +0x0068  the needle's [+0x2C][+0x38]
//   +0x006C  where the needle is anchored across
//
// +0x2C, +0x44, +0x65 and +0x67 are never written, and this does not write
// them either.
//
// Both sub-objects register with the container the caller hands in, through
// the sorted map at 0x005D7930 (nfs::stl::SortedInsert8), under the keys
// 0x00565190 and 0x00565270 -- addresses in .text, which is how that map is
// keyed, and they are written as the numbers they are.
//
// Nine of the ten names are looked up and, when the lookup answered
// something, appended to the list at +0x08: a node off the slot pool at
// 0x00466410, the value into the node's +0x08, and the node spliced in before
// the head. The splice is kept on the path where the pool answered nothing --
// the original writes through the null node there, and so does this. The four
// stores into +0x40, +0x48, +0x4C and +0x50 stand *below* the branch that
// skips the append (0x005A112F, 0x005A116C, 0x005A11A9, 0x005A11E4), so a
// lookup that answered nothing still clears its field.
//
// The tenth name, 'RPM', is not a lookup at all: it goes to 0x0058BBD0,
// nfs::sweep22::ExpandRecord_58bbd0, which walks this object's own children.
//
// One detail of the frame is worth putting down, because it is visible in the
// answer. The two float slots the original hands to 0x00514FD0 are its own
// incoming argument slots -- `lea ecx,[esp+0x28]` and `lea edx,[esp+0x28]` at
// 0x005A11ED and 0x005A11F5 reach [E+8] and [E+4], the second and the first
// argument, which MSVC reuses once the parameters are dead. It matters in one
// case only: 0x00514FD0 writes nothing for an element of kind 5, and then the
// word that lands in +0x6C is the leftover -- the container for the across
// slot. The locals below are seeded with the same words so that the case
// carries over.
//
// The frame carries an SEH registration (0x005A0EF0, 0x005A1214) with the try
// level walked 0 -> 1 -> 2 as the two sub-objects come alive. The module is
// built -fno-exceptions; neither the registration nor the unwind is
// reproduced.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

const void* Key(unsigned hash) { return reinterpret_cast<const void*>(hash); }

// 0x005AF1C0: nfs::str::HashUpperUnsigned, cdecl, plain `ret`.
using HashFn = unsigned(const char* text);

// 0x005D7930: nfs::stl::SortedInsert8, thiscall, `ret 0x8`.
using InsertFn = void* NFS_THISCALL(void* self, unsigned key,
                                    const void* value);

// 0x0058BBD0: nfs::sweep22::ExpandRecord_58bbd0, thiscall, `ret 0x4`.
using ExpandFn = void* NFS_THISCALL(void* self, unsigned key);

// 0x005251A0, 0x005251E0 and 0x00524850: the three screen lookups, all cdecl
// with a plain `ret` and the screen name first.
using SelectFn = void*(const char* screen, const void* key);

// 0x00466410: nfs::memory::PooledListNodes::Allocate, cdecl, plain `ret`.

// 0x00514FD0: nfs::frontend::ElementOrigin_514fd0, cdecl, plain `ret`.
using ElementOriginFn = void(void* element, float* across, float* down);

constexpr auto kFill = NFS_DATA_LOCATION(rdata_008A2624);        // "RPM_fill"
constexpr auto kTurboBacking = NFS_DATA_LOCATION(rdata_008A2604);  // "Drag_Turbo_Backing"
constexpr auto kTurboLines = NFS_DATA_LOCATION(rdata_008A25F0);  // "Drag_Turbo_Lines"
constexpr auto kUnits = NFS_DATA_LOCATION(rdata_008A2188);       // "3rdPersonSpeedUnits"
constexpr auto kSpeedBacking = NFS_DATA_LOCATION(rdata_008A25E0);  // "SPEED_BACKING"
constexpr auto kOwnName = NFS_DATA_LOCATION(rdata_008A25DC);     // "RPM"
constexpr auto kTacLines = NFS_DATA_LOCATION(rdata_008A2200);    // "TAC_Lines_7500"
constexpr auto kRedline = NFS_DATA_LOCATION(rdata_008A25D0);     // "RPM_Redline"
constexpr auto kNeedle = NFS_DATA_LOCATION(rdata_008A2228);      // "3rdPersonNeedle"
constexpr auto kGear = NFS_DATA_LOCATION(rdata_008A21F0);        // "3rdPersonGear"

// A node off the slot pool, spliced in before the head. The value goes into
// the node's +0x08 only when the pool answered; the splice happens either
// way, which is what the original does.
void AppendValue(void* head, void* value) {
    void* const node = ::nfs::memory::PooledListNodes::Allocate();
    if (node != nullptr) {
        At<void*>(node, 0x08) = value;
    }
    void* const last = At<void*>(head, 0x04);
    At<void*>(last, 0x00) = node;
    At<void*>(head, 0x04) = node;
    At<void*>(node, 0x04) = last;
    At<void*>(node, 0x00) = head;
}

}  // namespace

void* NFS_THISCALL Construct_5a0ef0(void* self, void* container,
                                    const char* screen, void*) {
    unsigned char* const head = static_cast<unsigned char*>(self) + 0x08;
    unsigned char* const first = static_cast<unsigned char*>(self) + 0x30;
    unsigned char* const second = static_cast<unsigned char*>(self) + 0x38;

    At<unsigned>(self, 0x00) = NFS_AT(rdata_008A1E80);
    At<void*>(self, 0x08) = head;
    At<void*>(self, 0x0c) = head;
    At<const char*>(self, 0x10) = screen;
    At<unsigned>(self, 0x18) = 2u;
    At<unsigned>(self, 0x1c) = 0;
    At<unsigned>(self, 0x20) = 0;
    At<unsigned>(self, 0x24) = 0;
    At<unsigned char>(self, 0x28) = 0;

    At<unsigned>(first, 0x00) = NFS_AT(sharedUnitAndBaseInterface, 0x4);
    At<void*>(first, 0x04) = container;
    ::nfs::Named<InsertFn>(&::nfs::stl::SortedInsert8)(container, CodeAddress(0x00565190u),
                                         first);
    At<unsigned>(first, 0x00) = NFS_AT(rdata_008A02A0, 0x2c);

    At<unsigned>(second, 0x00) = NFS_AT(sharedUnitAndBaseInterface, 0x4);
    At<void*>(second, 0x04) = container;
    ::nfs::Named<InsertFn>(&::nfs::stl::SortedInsert8)(container, CodeAddress(0x00565270u),
                                         second);
    At<unsigned>(second, 0x00) = NFS_AT(rdata_008A02A0, 0x54);
    At<unsigned>(first, 0x00) = NFS_AT(rdata_008A2630);

    At<unsigned>(self, 0x00) = NFS_AT(rdata_008A2604, 0x18);
    At<unsigned>(second, 0x00) = NFS_AT(rdata_008A2604, 0x14);
    At<unsigned>(self, 0x54) = 0;
    At<unsigned>(self, 0x58) = 0;
    At<unsigned>(self, 0x5c) = 0;
    At<unsigned>(self, 0x60) = 1u;
    At<unsigned char>(self, 0x64) = 0;
    At<unsigned char>(self, 0x66) = 0;

    void* found = ::nfs::Named<SelectFn>(&::nfs::frontend::SelectNodeOfKind1_5251a0)(
        screen, Key(::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_LOCATION_ADDRESS(kFill)))));
    if (found != nullptr) {
        AppendValue(head, found);
    }

    found = ::nfs::Named<SelectFn>(&::nfs::frontend::SelectNodeOfKind1_5251a0)(
        screen, Key(::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_LOCATION_ADDRESS(kTurboBacking)))));
    if (found != nullptr) {
        AppendValue(head, found);
    }

    found = ::nfs::Named<SelectFn>(&::nfs::frontend::SelectNodeOfKind1_5251a0)(
        screen, Key(::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_LOCATION_ADDRESS(kTurboLines)))));
    if (found != nullptr) {
        AppendValue(head, found);
    }

    found = ::nfs::Named<SelectFn>(&::nfs::frontend::SelectNodeOfKind1_5251a0)(
        screen, Key(::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_LOCATION_ADDRESS(kUnits)))));
    if (found != nullptr) {
        AppendValue(head, found);
    }

    found = ::nfs::Named<SelectFn>(&::nfs::frontend::SelectNodeOfKind1_5251a0)(
        screen, Key(::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_LOCATION_ADDRESS(kSpeedBacking)))));
    if (found != nullptr) {
        AppendValue(head, found);
    }

    ::nfs::Named<ExpandFn>(&::nfs::sweep22::ExpandRecord_58bbd0)(
        self, ::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_LOCATION_ADDRESS(kOwnName))));

    found = ::nfs::Named<SelectFn>(&::nfs::frontend::SelectNodeOfKind1_5251a0)(
        screen, Key(::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_LOCATION_ADDRESS(kTacLines)))));
    if (found != nullptr) {
        AppendValue(head, found);
    }
    At<void*>(self, 0x4c) = found;

    found = ::nfs::Named<SelectFn>(&::nfs::frontend::SelectByName)(
        screen, Key(::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_LOCATION_ADDRESS(kRedline)))));
    if (found != nullptr) {
        AppendValue(head, found);
    }
    At<void*>(self, 0x48) = found;

    found = ::nfs::Named<SelectFn>(&::nfs::frontend::SelectNodeOfKind1_5251a0)(
        screen, Key(::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_LOCATION_ADDRESS(kNeedle)))));
    if (found != nullptr) {
        AppendValue(head, found);
    }
    At<void*>(self, 0x40) = found;

    found = ::nfs::Named<SelectFn>(&::nfs::frontend::SelectNodeOfKind2_5251e0)(
        screen, Key(::nfs::Named<HashFn>(&::nfs::str::HashUpperUnsigned)(Text(NFS_LOCATION_ADDRESS(kGear)))));
    if (found != nullptr) {
        AppendValue(head, found);
    }
    At<void*>(self, 0x50) = found;

    void* const needle = At<void*>(self, 0x40);
    At<void*>(self, 0x68) = At<void*>(At<void*>(needle, 0x2c), 0x38);

    // The two slots below are the incoming argument words, and they still hold
    // the arguments; see the note at the head of the file.
    float across;
    float down;
    __builtin_memcpy(&across, &container, sizeof across);
    __builtin_memcpy(&down, &screen, sizeof down);
    ::nfs::Named<ElementOriginFn>(&::nfs::frontend::ElementOrigin_514fd0)(needle, &across, &down);
    ::nfs::StoreWord(self, 0x6cu, across);

    return self;
}

unsigned NFS_THISCALL SetDragTachometerRpmLimits(sim::RegisteredInterface* listener,
                                              unsigned redlineWord, unsigned scaleWord) {
    constexpr unsigned listenerOffset = 0x30;
    static_assert(offsetof(DragTachometer, redlineRpmWord) - listenerOffset == 0x28);
    static_assert(offsetof(DragTachometer, scaleRpmWord) - listenerOffset == 0x2c);
    auto* const owner = reinterpret_cast<volatile DragTachometer*>(
        reinterpret_cast<unsigned char*>(listener) - listenerOffset);
    asm volatile("" : "+r"(redlineWord), "+r"(scaleWord) : : "memory");
    owner->redlineRpmWord = redlineWord;
    owner->scaleRpmWord = scaleWord;
    return redlineWord;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005a0ef0, nfs::frontend::Construct_5a0ef0);
NFS_DIAGNOSTIC_CODE(0x005a0ef0, nfs::frontend::Construct_5a0ef0);
NFS_BIND_CODE(0x005a1240, nfs::frontend::SetDragTachometerRpmLimits);
NFS_DIAGNOSTIC_CODE(0x005a1240, nfs::frontend::SetDragTachometerRpmLimits);
