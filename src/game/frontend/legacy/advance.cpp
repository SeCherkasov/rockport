#include "game/world/vehicles/vehicle_chunk_publication.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "game/frontend/widgets/slider_row_list.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/field.h"
#include "game/frontend/legacy/marker_record.h"
#include "core/preserve.h"
#include "platform/win32/collidewatch.h"
#include "game/car/parts/carpart.h"
#include "game/frontend/garage/selectable_part_record.h"
#include "game/frontend/original_data/objects.h"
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

inline char* Bytes(void* self, unsigned offset) {
    return reinterpret_cast<char*>(self) + offset;
}

inline const char* Bytes(const void* self, unsigned offset) {
    return reinterpret_cast<const char*>(self) + offset;
}

}  // namespace

}  // namespace nfs::b17

// ========================================================== msvc ====

namespace nfs::math {

// ========================================================== math ====

using nfs::b17::At;
using nfs::b17::Bytes;
using nfs::b17::Global;

}  // namespace nfs::math

namespace nfs::stl {

// =========================================================== stl ====

using nfs::b17::At;
using nfs::b17::Bytes;
using nfs::b17::Global;

}  // namespace nfs::stl

namespace nfs::frontend {

// ======================================================= unknown ====

using nfs::b17::At;
using nfs::b17::Bytes;
using nfs::b17::Global;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

// 0x0045F2C0. The answer is the node the cursor stood on BEFORE the step --
// eax is loaded at the top and never written again. 0x00591873 stores it.
void* NFS_THISCALL Advance_45f2c0(void* self) {
    const int depth = At<int>(self, 0x18) + 1;
    void* const node = At<void*>(self, 0x10);
    if (node == nullptr) {
        return nullptr;
    }
    void* const next = At<void*>(node, 0);
    if (depth > At<int>(self, 0x1c)) {
        At<int>(self, 0x1c) = depth;
    }
    At<void*>(self, 0x10) = next;
    At<int>(self, 0x18) = depth;
    return node;
}

using nfs::b17::At;

// 0x00466BF0. 0 and 0x7FFFFFFF both mean "not set"; the callers `fild` the
// field right after, so it is an integer and not a pointer.
int NFS_THISCALL HasValue_466bf0(const void* self) {
    const int value = At<int>(self, 0);
    return (value != 0 && value != 0x7fffffff) ? 1 : 0;
}

using nfs::b17::At;

// 0x00469120. Both conditions, or zero.
int NFS_THISCALL Check_469120(const void* self) {
    if ((At<unsigned char>(self, 0x12c) & 0x04u) == 0u) {
        return 0;
    }
    return At<unsigned char>(self, 0) == 2u ? 1 : 0;
}

using nfs::b17::At;
using nfs::b17::Bytes;

using nfs::b17::At;

using nfs::b17::At;


// nfs::math

// nfs::unknown

// 0x00514DF0. Four conditions in a row, all of them on the object hanging at
// +0x54; any one of them failing gives zero. The last pair is a signed
// comparison (`jg`), so +0x10 == +0xC still counts as a match.
//
// The answer is built in `al` alone -- the upper bytes of eax are left holding
// the +0x54 pointer on the true path. Callers test the byte.
bool Matches_514df0(void* owner, const void* key) {
    if (owner == nullptr) {
        return false;
    }
    void* const held = nfs::b17::At<void*>(owner, 0x54);
    if (held == nullptr) {
        return false;
    }
    if (nfs::b17::At<const void*>(held, 0x30) != key) {
        return false;
    }
    return nfs::b17::At<int>(held, 0x10) <= nfs::b17::At<int>(held, 0xc);
}

// 0x005155E0, 15 callers. The switch on self[0x18] is a switch in name only:
// the jump table at 0x00515628 holds two entries, 0x00515602 and 0x00515610,
// the bodies behind them are byte for byte the same, the first falls through
// into the second, and the default lands on the second as well. Every one of
// the twelve types therefore does the same two stores.
void SetPair38_5155e0(void* self, unsigned first, unsigned second) {
    if (self == nullptr) {
        return;
    }
    void* const target = At<void*>(self, 0x2c);
    At<unsigned>(target, 0x38) = first;
    At<unsigned>(target, 0x3c) = second;
    At<unsigned>(self, 0x1c) |= 0x00400000u;
}

using nfs::b17::At;

// 0x00516A90. The null test is on the SUM, not on the field: `add eax,0xd8`
// then `je`. Kept in integers on purpose -- written as pointer arithmetic, GCC
// is entitled to fold the test away, because a pointer plus 0xd8 cannot be null.
void* NFS_THISCALL FirstWithField20_516a90Body(const void* self) {
    const unsigned base = At<unsigned>(self, 0) + 0xd8u;
    if (base == 0u) {
        return nullptr;
    }
    void* node = *reinterpret_cast<void**>(base + 0x0cu);
    while (node != nullptr) {
        if (At<void*>(node, 0x20) != nullptr) {
            return node;
        }
        node = At<void*>(node, 0x08);
    }
    return nullptr;
}

// The original writes edx nowhere; 0x0055D360 loads [esi+0x10] into it one
// instruction before the call and pushes it one instruction after. See
// core/preserve.h. `this` is the only argument, so nothing is copied.
NFS_KEEP_EDX_THISCALL_R(0, void*, FirstWithField20_516a90, (const void*),
                        FirstWithField20_516a90Body)

// 0x0056C5E0, 8 callers. Zero the first 0x200 bytes in one sweep, then the
// fields above them one at a time, and leave the word at +0x200 holding two.
//
// The gap is the original's: the byte at +0x233 and the word at +0x234 are
// never written.
void* NFS_THISCALL feDialogConfig_feDialogConfig(void* self) {
    ::nfs::ZeroWordsBlock(self, 0x80u);

    for (unsigned offset = 0x204u; offset <= 0x22cu; offset += 4u) {
        At<unsigned>(self, offset) = 0u;
    }
    At<unsigned char>(self, 0x230) = 0u;
    At<unsigned char>(self, 0x231) = 0u;
    At<unsigned char>(self, 0x232) = 0u;
    At<unsigned>(self, 0x238) = 0u;
    At<unsigned>(self, 0x23c) = 0u;

    At<unsigned>(self, 0x200) = 2u;
    return self;
}

// 0x0056D750, 6 callers. thiscall: `movzx eax,BYTE PTR [ecx]` before ecx is
// written, and a plain `ret`.
//
// A switch over the byte at the head of the object. The original spends a
// 28-entry byte table at 0x0056D778 and a two-entry jump table at 0x0056D770
// on it -- MSVC's shape for a switch whose cases all answer one of two
// constants. The table below is those 28 bytes, read out of the image:
// 0x70..0x77 and 0x83 answer one, everything else inside 0x6E..0x89 answers
// zero, and everything outside the range answers one through the `ja`.
//
// The table is ours, not the game's: nothing here should reference
// 0x0056D778, and `make consts` should stay quiet about this function.


// 0x0056E010. A jump table at 0x0056E060 with nine entries, each of them a
// `mov eax,<constant>; ret 4`. The table is read out rather than guessed, and
// two things in it do not follow the pattern: entry 6 shares its target with
// the default, and entry 8 sits after the default in the body.
//
// The bound is `ja`, unsigned, so a negative argument takes the default.
unsigned NFS_STDCALL HashFor_56e010(unsigned code) {
    switch (code) {
        case 0: return 0xb94fd70eu;
        case 1: return 0x034fa2c1u;
        case 2: return 0x6f547e4cu;
        case 3: return 0x4930f5fcu;
        case 4: return 0xa15e4505u;
        case 5: return 0xee1edc76u;
        case 8: return 0x213cc8d1u;
        default: return 0x7818f85eu;
    }
}

// 0x005768A0, 8 callers. One code turned into another through a byte map at
// 0x00576950 and a jump table at 0x00576914, both read out of the image; every
// arm of the table is `mov eax,<constant>; ret`, so the whole thing is a
// lookup and it is written here as one.
//
// The domain is 23..132 -- `add eax,-23` followed by an unsigned `cmp` against
// 0x6D -- and everything outside it answers zero, as does every code inside it
// that the map sends to the default arm.
unsigned CodeFor_5768a0(int code) {
    switch (code) {
        case 23:  return 0x0bu;
        case 44:  return 0x0cu;
        case 62:  return 0x0fu;
        case 63:  return 0x0eu;
        case 66:
        case 67:  return 0x0du;
        case 69:  return 0x10u;
        case 76:
        case 78:  return 0x17u;
        case 77:
        case 79:
        case 80:
        case 81:
        case 82:  return 0x28u;
        case 83:
        case 91:  return 0x2cu;
        case 99:
        case 100:
        case 101:
        case 102:
        case 103:
        case 104:
        case 107:
        case 108:
        case 109:
        case 110:
        case 111:
        case 112: return 0x2eu;
        case 105:
        case 106:
        case 113:
        case 114: return 0x2bu;
        case 115:
        case 123: return 0x30u;
        case 131: return 0x12u;
        case 132: return 0x11u;
        default:  return 0u;
    }
}

// 0x005769C0. A jump table at 0x00576A00 with seven entries, each of them a
// `mov eax,N; ret` -- read out, the seven constants are 4 through 0x0A in
// order, so the whole thing is "add four". The bound is tested with `ja`, an
// unsigned compare, so a negative argument falls to the default zero.
unsigned MapCode_5769c0(unsigned code) {
    if (code > 6u) {
        return 0u;
    }
    return code + 4u;
}

// 0x00576C50. Take the first free slot of the table that starts at the object
// itself -- records of twelve bytes, free means the first field is zero -- and
// fill it with the pair of arguments and a one.
//
// The scan covers indices 0 through 0x3E and no further: the counter is
// compared with 0x3F AFTER it was raised, so the sixty-fourth record is never
// looked at. That is the original's own off-by-one and it is kept.
//
// What comes back is eax as the original leaves it: the address of the record
// on the found path, and the bare counter 0x3F when nothing was free.
unsigned NFS_THISCALL Reserve_576c50(void* self, void* first, void* second) {
    FEMarkerRecord* entry = FEMarkerRecordAt(self, 0);
    unsigned index = 0u;
    while (entry->key_0 != 0u) {
        ++index;
        entry = FEMarkerRecordBytes(entry, 0xcu);
        if (index >= 0x3fu) {
            return index;
        }
    }
    FEMarkerRecord* const slot = FEMarkerRecordAt(self, index);
    ::nfs::StoreWord<unsigned>(slot, offsetof(FEMarkerRecord, key_0), static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(first)));
    ::nfs::StoreWord<unsigned>(slot, offsetof(FEMarkerRecord, key_1), static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(second)));
    ::nfs::StoreWord<unsigned>(slot, offsetof(FEMarkerRecord, active), 1u);
    return reinterpret_cast<unsigned>(slot);
}

// 0x00592410, 10 callers. Two lists live side by side in the object: one
// headed at this+0x8 (sentinel this+0x4), the other headed at this+0x10
// (sentinel this+0xC) with its cursor parked in this+0x28. Walk both in step
// and answer with the node of the second list that stands where `key` stands
// in the first.
//
// The node-is-link-minus-four addressing is the same as 0x007AEB90's, and so
// is the `test esi,esi` on an address inside `this` that cannot be null; it is
// dropped here for the same reason.
void* NFS_THISCALL Counterpart_592410(void* self, const void* key) {
    return static_cast<SliderRowList*>(self)->DatumForRow(key);
}

using nfs::b17::At;
using nfs::b17::Bytes;

using nfs::b17::At;
using nfs::b17::Bytes;

using nfs::b17::At;

using nfs::b17::At;
using nfs::b17::Bytes;
using nfs::b17::Global;

using nfs::b17::At;

using nfs::b17::At;

// 0x00739860. 0x009B09C4 holds the address of the table, not the table.
void* NFS_THISCALL Lookup_739860(const void* self) {
    auto* const car_part = static_cast<const ::nfs::car::CarPart*>(self);
    void** const table = *reinterpret_cast<void***>(NFS_AT(bss_009B09C4));
    return table[car_part->field_7];
}

// 0x00747C00. The element at a global index over a ring of blocks: each node
// holds a count at +0x38 and an array of fourteen-byte elements at +0x34, and
// the ring closes on the object itself.
void* NFS_THISCALL ElementAt_747c00(void* self, int index) {
    if (index < 0) {
        return nullptr;
    }
    void* node = At<void*>(self, 0);
    while (node != self) {
        const int count = At<int>(node, 0x38);
        if (index < count) {
            return At<char*>(node, 0x34) + index * 0xe;
        }
        index -= count;
        node = At<void*>(node, 0);
    }
    return nullptr;
}

// 0x0074D070, 6 callers, and 0x0074D0D0 below it is the same function with a
// different constant.
//
// The same index Lookup_739730 walks: a slot word at +0xA of the object picks
// a short list out of +0x14 of the object behind 0x009B09D4, the list's first
// entry is its length, and the entries after it index the eight-byte records
// at +0x1C. Here the search is by the key in the record's first word.
//
// The `test eax,eax` after the match (`85 c0 74 f6`) is on the record ADDRESS,
// not on the key; it can only fire when the record table and the index are
// both zero, and it is kept because it is there.
void* NFS_THISCALL LookupEbb03e66_74d070(const void* self) {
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
        if (At<unsigned>(entry, 0) == 0xebb03e66u) {
            if (entry == nullptr) {
                return nullptr;
            }
            return At<void*>(entry, 4);
        }
    }
    return nullptr;
}

// 0x007A9E60. Put the table at 0x008B7518 into the object and copy the source
// from +0x0C through +0x28 -- two dwords at +0x04 and +0x08 are deliberately
// skipped, and two of the copied fields are single bytes (+0x1C and +0x28).
void* NFS_THISCALL CopyInto_7a9e60(void* self, const void* source) {
    return static_cast<SelectablePartRecord*>(self)->CopyFrom(
        static_cast<const SelectablePartRecord*>(source));
}

// 0x007AEB90, 10 callers. A singly linked list embedded in `this` at +0x1B4,
// with the node sitting four bytes before its own link word: the head link is
// at this+0x1B4, so the sentinel node is this+0x1B0 and every node is reached
// as link - 4.
//
// The key is one field of the object hanging off the node at +0xC. Which
// field it is -- +0x18 or +0x10 -- is decided by the byte at +0x1C of the
// argument, and the same choice is made on both sides of the comparison.
void* NFS_THISCALL FindByKey_7aeb90(void* self, const void* key) {
    return static_cast<CarCustomizeManager*>(self)->FindPartBySlot(
        static_cast<const SelectablePartRecord*>(key));
}

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0045f2c0, nfs::frontend::Advance_45f2c0);
NFS_DIAGNOSTIC_CODE(0x0045f2c0, nfs::frontend::Advance_45f2c0);
NFS_BIND_CODE(0x00466bf0, nfs::frontend::HasValue_466bf0);
NFS_DIAGNOSTIC_CODE(0x00466bf0, nfs::frontend::HasValue_466bf0);
NFS_BIND_CODE(0x00469120, nfs::frontend::Check_469120);
NFS_DIAGNOSTIC_CODE(0x00469120, nfs::frontend::Check_469120);
NFS_BIND_CODE(0x00514df0, nfs::frontend::Matches_514df0);
NFS_DIAGNOSTIC_CODE(0x00514df0, nfs::frontend::Matches_514df0);
NFS_BIND_CODE(0x005155e0, nfs::frontend::SetPair38_5155e0);
NFS_DIAGNOSTIC_CODE(0x005155e0, nfs::frontend::SetPair38_5155e0);
NFS_BIND_CODE(0x00516a90, nfs::frontend::FirstWithField20_516a90);
NFS_DIAGNOSTIC_CODE(0x00516a90, nfs::frontend::FirstWithField20_516a90);
NFS_BIND_CODE(0x0056c5e0, nfs::frontend::feDialogConfig_feDialogConfig);
NFS_DIAGNOSTIC_CODE(0x0056c5e0, nfs::frontend::feDialogConfig_feDialogConfig);
NFS_BIND_CODE(0x0056e010, nfs::frontend::HashFor_56e010);
NFS_DIAGNOSTIC_CODE(0x0056e010, nfs::frontend::HashFor_56e010);
NFS_BIND_CODE(0x005768a0, nfs::frontend::CodeFor_5768a0);
NFS_DIAGNOSTIC_CODE(0x005768a0, nfs::frontend::CodeFor_5768a0);
NFS_BIND_CODE(0x005769c0, nfs::frontend::MapCode_5769c0);
NFS_DIAGNOSTIC_CODE(0x005769c0, nfs::frontend::MapCode_5769c0);
NFS_BIND_CODE(0x00576c50, nfs::frontend::Reserve_576c50);
NFS_DIAGNOSTIC_CODE(0x00576c50, nfs::frontend::Reserve_576c50);
NFS_BIND_CODE(0x00592410, nfs::frontend::Counterpart_592410);
NFS_DIAGNOSTIC_CODE(0x00592410, nfs::frontend::Counterpart_592410);
NFS_BIND_CODE(0x00739860, nfs::frontend::Lookup_739860);
NFS_DIAGNOSTIC_CODE(0x00739860, nfs::frontend::Lookup_739860);
NFS_BIND_CODE(0x00747c00, nfs::frontend::ElementAt_747c00);
NFS_DIAGNOSTIC_CODE(0x00747c00, nfs::frontend::ElementAt_747c00);
NFS_BIND_CODE(0x0074d070, nfs::frontend::LookupEbb03e66_74d070);
NFS_DIAGNOSTIC_CODE(0x0074d070, nfs::frontend::LookupEbb03e66_74d070);
NFS_BIND_CODE(0x007a9e60, nfs::frontend::CopyInto_7a9e60);
NFS_DIAGNOSTIC_CODE(0x007a9e60, nfs::frontend::CopyInto_7a9e60);
NFS_BIND_CODE(0x007aeb90, nfs::frontend::FindByKey_7aeb90);
NFS_DIAGNOSTIC_CODE(0x007aeb90, nfs::frontend::FindByKey_7aeb90);
