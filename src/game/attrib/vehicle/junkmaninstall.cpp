#include <bit>
#include "game/attrib/vehicle/junkman_slot_operations.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/instances/attrib.h"

#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"
#include "game/attrib/vehicle/junkman_slot_table.h"

#include "game/attrib/instances/attrib.h"

namespace nfs::attrib {
bool ReadFlagBit_66b8b0(void* owner, unsigned bit);;
using ReadFlagBit_66b8b0Fn = bool(void* owner, unsigned bit);;
}  // namespace nfs::attrib

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
unsigned NFS_STDCALL MakeUniqueCollectionKey(unsigned class_key, const char* prefix, bool rehash);
void NFS_THISCALL CursorRelease(EntryCursor* self);
}  // namespace nfs::attrib
namespace nfs::sweep47 {
}  // namespace nfs::sweep47



// Installing a junkman part into one slot of a car, and the blended form of
// the same thing.
//
// Both bodies belong to the family junkmanslots.cpp already describes: the
// fixed table of upgrade slots at 0x008F87A0, the bitmask attribute
// 0xCDC136E8 ("junkman_current") that says which slots carry a part, and the
// reference 0x171737E9 ("junkman") that names the collection the parts come
// from. The names come back from `python3 -m nfsre names`.
//
//   0x00678150  puts the part named by the slot's own descriptor onto the car
//               and lights the slot's bit;
//   0x00678730  does the same for a share between two parts -- it reads two
//               references out of one array-valued entry, blends them through
//               0x00677CE0, and installs the result.
//
// Both work on a *copy* of the caller's handle and only hand it back at the
// very end, through HandleAssign; a step that refuses leaves the caller's
// handle untouched. That is the same shape CarrySlotsUpToLimit_67c080 has in
// junkmanslots.cpp, and it is why every failure path here releases the copy
// and answers false without assigning.
//
// The exception frames of both originals are dropped -- the module is built
// -fno-exceptions and the frames' only work is to take the cursor, the handles
// and the references apart during an unwind. The state byte that counts up and
// down beside them (`mov BYTE PTR [esp+0x7C],N`) goes with them. What is NOT
// dropped is the destructor order on the normal paths: it is written out
// below exactly as the original runs it.
//
// Both are cdecl with a bare `ret` and answer a byte in al.

namespace nfs::attrib {
namespace {

// One row of the table at 0x008F87A0, as junkmanslots.cpp names it. The field
// at +0x08 does double duty and it is worth saying so: the walk uses a zero
// there to end the table, and both bodies below then use the same word as the
// attribute key they look the slot's entry up under (0x0067827B, 0x00678847).
struct SlotDescriptor {
    unsigned slot;         // +0x00
    unsigned unknown_04;
    unsigned present;      // +0x08  zero ends the table; also the entry's key
    unsigned unknown_0c;
    unsigned key_10;       // +0x10  the level is written under this key
    unsigned key_14;       // +0x14
    unsigned key_18;       // +0x18
};
static_assert(sizeof(SlotDescriptor) == 0x1c, "a slot descriptor is 0x1C bytes");

// The row whose slot number is `slot`. 0x00678150 walks the table inline
// (0x006781E9..0x00678204) and 0x00678730 calls 0x0066B850 to do it
// (0x006787D6); the two walks are the same instructions, including the read of
// the next row's flag before the step. The base is pinned so GCC cannot fold
// 0x008F87A0 and 0x008F87A8 into one address.
inline SlotDescriptor* FindSlot(unsigned slot) {
    if (*reinterpret_cast<const unsigned*>(JunkmanFirstPresenceAddress()) == 0) {
        return nullptr;
    }
    auto* entry = reinterpret_cast<SlotDescriptor*>(JunkmanSlotTableAddress());
    __asm__("" : "+r"(entry));
    for (;;) {
        if (entry->slot == slot) {
            return entry;
        }
        const unsigned more = entry[1].present;
        ++entry;
        if (more == 0) {
            return nullptr;
        }
    }
}

// "junkman_current", the word of installed-slot bits, and "junkman", the
// reference to the collection the parts live in.
constexpr unsigned kJunkmanCurrent = 0xcdc136e8u;

// The type key every one of these entries has to carry: the hash of
// "Attrib::RefSpec", which attrib.h records against CollectionRef.
constexpr unsigned kRefSpecType = 0x2b936eb7u;

// The class the renamed collection is created under (0x0067837E, 0x00678982).
// It does not resolve in data/hash_names.txt, so it is left as the number.
constexpr unsigned kRenameClass = 0x4a97ec8fu;

// 0x00668310, not restored. thiscall, no stack arguments, bare `ret`: the
// value of 0xCDC136E8 on the handle, falling back on the four-byte default.
using CurrentWordFn = const unsigned* NFS_THISCALL(void* handle);

// 0x006682F0, not restored. thiscall, no stack arguments, bare `ret`: the
// value of 0x171737E9 on the handle, falling back on the twelve-byte default
// -- the width of a CollectionRef, which HandleInitFromRef then reads.
using JunkmanRefFn = CollectionRef* NFS_THISCALL(void* handle);

// 0x004596E0, not restored. thiscall, one stack argument, `ret 0x4`. Drops the
// named attribute, but only while the handle owns its own data -- it tests
// that bit itself at 0x004596E5. Both call sites test it as well, and that is
// written out below because the original writes it out.

// 0x006679B0 and 0x00667990, neither restored. thiscall, one stack argument,
// `ret 0x4`. Both compare the two key words of a pair of references and ignore
// the cached collection; they answer opposite senses, and the two bodies below
// use one each. 0x006679B0 is `!=` (0x006679C9 inverts through `sete`),
// 0x00667990 is `==`.
using RefsDifferFn = unsigned char NFS_THISCALL(const CollectionRef* self,
                                                const CollectionRef* other);
using RefsEqualFn = unsigned char NFS_THISCALL(const CollectionRef* self,
                                               const CollectionRef* other);

// 0x00455C40, ours (attrib/uniquename.cpp). NFS_STDCALL, three stack
// arguments, `ret 0xC`. Both call sites load ecx as well and it is dead: the
// body never reads it.
using UniqueKeyFn = unsigned NFS_STDCALL(unsigned class_key, const char* prefix,
                                         bool rehash);

// 0x0066B850, not restored. cdecl, one stack argument, bare `ret`: FindSlot as
// a call rather than inline.
using FindSlotFn = SlotDescriptor*(unsigned slot);

// 0x0066B8B0, not restored. cdecl, two stack arguments, bare `ret`; answer in
// al. Whether bit `slot` is already lit in 0xCDC136E8 on the handle.
using HasBitFn = bool (void* handle, unsigned slot);

// 0x00678530, not restored. cdecl, two stack arguments, bare `ret`. Its answer
// is dropped at the one call site here (0x0067877B).
using ClearSlotFn = unsigned char(void* handle, unsigned slot);

// 0x00678150, the body just above. The original reaches it by address
// (`call 0x00678150` at 0x006789E1), so it is reached by address here as well
// -- a call by name would step over whatever else is installed there.
using InstallSlotFn = unsigned char(void* handle, unsigned slot);

// 0x0066F030, not restored. thiscall, one stack argument, `ret 0x4`: the
// reference at index N under the cursor, falling back on the twelve-byte
// default.
using RefAtFn = CollectionRef* NFS_THISCALL(EntryCursor* cursor, int index);

// 0x00677A80, not restored. Takes both its arguments in registers and nothing
// on the stack -- the slot in eax (`mov ebx,eax` is its second instruction)
// and the handle in edi (`test BYTE PTR [edi+0x10],0x1` its third) -- and ends
// on a bare `ret`. No C++ convention delivers that pair, so it is reached
// through the thunk from core/preserve.h; the register arguments come first in
// the list, in the order the macro is named for. Its one call site here loads
// both at 0x00678821 and 0x00678823.
//
// What it does: clears bit `slot` from 0xCDC136E8 and drops the slot's two
// keys, so the blend below starts from a car that does not already carry the
// part it is about to install.
NFS_PASS_EAX_EDI_CDECL_R(0, void, DetachSlot_677a80,
                         (unsigned slot, CollectionHandle* handle),
                         0x00677a80u)

// The prefix the renamed collection is built from: a string pointer the
// instance data keeps 0x24 in from its base. Both bodies reach it the same
// way, through the copy's cached base rather than through its collection
// (0x00678374, 0x00678978).
inline const char* RenamePrefix(const CollectionHandle& handle) {
    return *reinterpret_cast<const char* const*>(
        static_cast<unsigned>(handle.base) + 0x24u);
}

}  // namespace

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using CursorReleaseFn = decltype(::nfs::attrib::CursorRelease);

// 0x00678150 -- cdecl, two stack arguments, bare `ret`; answer in al.
//
// Install the part the slot's descriptor names onto `target`, and light the
// slot's bit in 0xCDC136E8.
//
// The bit is asked about first, on the caller's own handle, and a slot that is
// already lit answers true without touching anything (0x006781B5) -- that is
// the one path that returns true without an assignment. After it the work goes
// onto a copy.
//
// The entry the slot's key names has to be an Attrib::RefSpec (0x006782BD);
// its value is read the short way first -- a scalar has its address cached in
// the cursor at +0x0C and CursorGetValuePtr is only called when that is empty,
// which is the shape at 0x006782C8 -- and a missing value falls back on the
// twelve-byte default block.
//
// The reference so found is compared against the one the picked part actually
// resolves to. When they name the same collection there is nothing to move and
// the body goes straight to lighting the bit; when they differ the copy is
// either renamed under a fresh key of class 0x4A97EC8F (a copy that does not
// own its data, 0x00678374) or has the slot's old entry dropped (a copy that
// does, 0x00678398), and the new reference is added under the slot's key.
//
// Only when the word is written back does the copy go home.
bool InstallJunkmanSlot_678150(CollectionHandle* target, unsigned slot) {
    CollectionHandle work;
    CollectionHandle::CopyPhysicsVehicle(&work, target);

    // 0x00678189. The mask is read off the caller's handle, not the copy.
    const unsigned* mask =
        static_cast<const unsigned*>(target->ValuePointer(kJunkmanCurrent, 0));
    if (mask == nullptr) {
        mask = static_cast<const unsigned*>(DefaultValuePtr(4));
    }

    // 0x006781A5. `shl edx,cl` -- the slots the table carries are 0 through 6.
    const unsigned bit = 1u << slot;
    if ((*mask & bit) != 0) {
        HandleRelease(&work);
        return true;
    }

    if (JunkmanSlotOperations::HasPart(target, slot) == 0) {
        HandleRelease(&work);
        return false;
    }

    const SlotDescriptor* const entry = FindSlot(slot);
    if (entry == nullptr) {
        HandleRelease(&work);
        return false;
    }

    // 0x0067822A. Both words have to be there; 0x00678501 is the refusal.
    const unsigned slotKey = entry->present;
    const unsigned groupKey = entry->key_14;
    if (slotKey == 0 || groupKey == 0) {
        HandleRelease(&work);
        return false;
    }

    // 0x00678242 -- read before any of the work below, and off `target`.
    unsigned word = *::nfs::CodeAt<CurrentWordFn>(0x00668310u)(target);

    if ((work.flags & kHandleFlagOwnsData) != 0) {
        ::nfs::attrib::CollectionHandle::RemoveAttributeIfWritable(&work, kJunkmanCurrent);
    }

    EntryCursor cursor;
    CursorInitEmpty(&cursor);

    bool answer = false;
    if (HandleTryFindCursor(&work, slotKey, &cursor) &&
        CursorGetTypeKey(&cursor) == kRefSpecType) {
        void* value = cursor.value;
        if (value == nullptr) {
            value = CursorGetValuePtr(&cursor, 0);
            if (value == nullptr) {
                value = DefaultValuePtr(12);
            }
        }

        CollectionRef wanted;
        wanted.CopyFrom(static_cast<CollectionRef*>(value));

        CollectionHandle junkman;
        junkman.InitializeFromRef(
                          ::nfs::CodeAt<JunkmanRefFn>(0x006682f0u)(&work), 0,
                          nullptr);

        CollectionHandle picked;
        CollectionHandle::ScaleUpgradeAttributes(
            &picked, &wanted, &junkman, groupKey);

        if (picked.collection != nullptr) {
            // 0x00678339 -- the three words are cleared before the build.
            CollectionRef found = {0u, 0u, nullptr};
            found.SetCollection(picked.collection);

            // 0x00678365: equal refs skip the move outright.
            bool proceed = true;
            if (::nfs::CodeAt<RefsDifferFn>(0x006679b0u)(&found, &wanted) != 0) {
                if ((work.flags & kHandleFlagOwnsData) == 0) {
                    const unsigned key = ::nfs::Named<UniqueKeyFn>(&::nfs::attrib::MakeUniqueCollectionKey)(
                        kRenameClass, RenamePrefix(work), false);
                    CollectionHandle::RenameJunkmanCollection(&work, key, 0);
                } else {
                    ::nfs::attrib::CollectionHandle::RemoveAttributeIfWritable(&work, slotKey);
                }
                proceed = CollectionHandle::WriteReferences(
                    &work, slotKey, &found, 1);
            }

            if (proceed) {
                // 0x00678403. The original reuses the incoming argument slot
                // as the temporary it hands over by address.
                word |= bit;
                const unsigned written = word;
                if (CollectionHandle::WriteWords(
                        &work, kJunkmanCurrent, &written, 1)) {
                    HandleAssign(target, &work);
                    answer = true;
                }
            }

            if (found.collection != nullptr) {
                found.Release();
            }
        }

        HandleRelease(&picked);
        HandleRelease(&junkman);
        if (wanted.collection != nullptr) {
            wanted.Release();
        }
    }

    ::nfs::Named<CursorReleaseFn>(&::nfs::attrib::CursorRelease)(&cursor);
    HandleRelease(&work);
    return answer;
}

// 0x00678730 -- cdecl, four stack arguments, bare `ret`; answer in al.
//
// The blended form. `share` picks a point between two parts held in one
// array-valued entry; `level` is the number written back under the slot's
// second key.
//
// The two ends of the range are read by index out of the same cursor, and
// which indices those are depends on how many values the entry carries: two
// values give (0, 1) and three give (1, 2), which is the shape at
// 0x006788A1..0x006788B9. Fewer than two is a refusal (0x0067889B).
//
// The float comparisons are both taken from the original's `fnstsw` pair and
// they do not read the same way:
//
//   * 0x0067876D is `test ah,0x41` with `jp`, so the branch away covers
//     "greater" and "unordered" together -- the condition to do the blend at
//     all is `!(share <= 0)`, not `share > 0`. A share at or below nought
//     clears the slot through 0x00678530 and answers true;
//   * 0x006787D0 is `test ah,0x41` with `je`, and `je` after that mask is ZF,
//     which is set only when both C3 and C0 are clear -- that is "greater"
//     alone. So a share above 1.0 is a refusal and a NaN is not.
//
// Both readings are the ones docs/RULES.md records for those two masks.
bool BlendJunkmanSlot_678730(CollectionHandle* target, unsigned slot, int level,
                             float share) {
    CollectionHandle work;
    CollectionHandle::CopyPhysicsVehicle(&work, target);

    // 0x00678758, against 0.0f at 0x00890968.
    if (share <= 0.0f) {
        ::nfs::CodeAt<ClearSlotFn>(0x00678530u)(target, slot);
        HandleRelease(&work);
        return true;
    }

    // 0x006787B5: the cap is asked of the copy, not of the caller's handle.
    if (JunkmanSlotOperations::ReadMaxLevel(&work, std::bit_cast<int>(slot)) <= 0) {
        HandleRelease(&work);
        return false;
    }

    // 0x006787C1, against 1.0f at 0x0089096C.
    if (share > 1.0f) {
        HandleRelease(&work);
        return false;
    }

    const SlotDescriptor* const entry =
        ::nfs::CodeAt<FindSlotFn>(0x0066b850u)(slot);
    if (entry == nullptr) {
        HandleRelease(&work);
        return false;
    }

    const unsigned slotKey = entry->present;
    if (slotKey == 0) {
        HandleRelease(&work);
        return false;
    }

    // 0x00678815 -- asked of the caller's handle and kept for the tail, where
    // it decides whether the plain install has to run on top of the blend.
    const bool already =
        ::nfs::Named<::nfs::attrib::ReadFlagBit_66b8b0Fn>(&::nfs::attrib::ReadFlagBit_66b8b0)(target, slot) != 0;

    // 0x00678827. Takes the slot in eax and the copy in edi.
    DetachSlot_677a80(slot, &work);

    EntryCursor cursor;
    CursorInitEmpty(&cursor);

    bool answer = false;
    if (HandleTryFindCursor(&work, slotKey, &cursor) &&
        CursorGetTypeKey(&cursor) == kRefSpecType &&
        CursorGetCount(&cursor) >= 2) {
        // 0x006788A8: three values shift the pair along by one.
        unsigned lowIndex = 0;
        unsigned highIndex = 1;
        if (CursorGetCount(&cursor) == 3) {
            lowIndex = 1;
            highIndex = 2;
        }

        CollectionRef low;
        low.CopyFrom(::nfs::CodeAt<RefAtFn>(0x0066f030u)(
                          &cursor, static_cast<int>(lowIndex)));

        CollectionRef high;
        high.CopyFrom(::nfs::CodeAt<RefAtFn>(0x0066f030u)(
                           &cursor, static_cast<int>(highIndex)));

        // 0x006788E9: all four key words have to be there.
        if (low.class_key != 0 && high.class_key != 0 &&
            low.collection_key != 0 && high.collection_key != 0) {
            CollectionHandle blended;
            CollectionHandle::BlendUpgradeAttributes(
                &blended, &low, &high, share);

            if (blended.collection != nullptr) {
                // 0x0067893D -- cleared before the build, as above.
                CollectionRef made = {0u, 0u, nullptr};
                made.SetCollection(blended.collection);

                // 0x00678969: a blend that landed back on the low end is
                // already installed -- the original jumps straight into the
                // tail, past the assignment, and answers true.
                if (::nfs::CodeAt<RefsEqualFn>(0x00667990u)(&made, &low) != 0) {
                    answer = true;
                } else {
                    if ((work.flags & kHandleFlagOwnsData) == 0) {
                        const unsigned key =
                            ::nfs::Named<UniqueKeyFn>(&::nfs::attrib::MakeUniqueCollectionKey)(
                                kRenameClass, RenamePrefix(work), false);
                        CollectionHandle::RenameJunkmanCollection(&work, key, 0);
                    }

                    if (CollectionHandle::WriteReferences(
                            &work, slotKey, &made, 1) &&
                        CollectionHandle::WriteWords(
                            &work, entry->key_10,
                            reinterpret_cast<const unsigned*>(&level), 1)) {
                        // 0x006789CE. A car that did not carry the slot yet is
                        // done; one that did needs the plain install on top,
                        // and its refusal is ours.
                        if (!already ||
                            ::nfs::CodeAt<InstallSlotFn>(0x00678150u)(
                                &work, slot) != 0) {
                            HandleAssign(target, &work);
                            answer = true;
                        }
                    }
                }

                if (made.collection != nullptr) {
                    made.Release();
                }
            }

            HandleRelease(&blended);
        }

        if (high.collection != nullptr) {
            high.Release();
        }
        if (low.collection != nullptr) {
            low.Release();
        }
    }

    ::nfs::Named<CursorReleaseFn>(&::nfs::attrib::CursorRelease)(&cursor);
    HandleRelease(&work);
    return answer;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00678150, nfs::attrib::InstallJunkmanSlot_678150);
NFS_DIAGNOSTIC_CODE(0x00678150, nfs::attrib::InstallJunkmanSlot_678150);
NFS_BIND_CODE(0x00678730, nfs::attrib::BlendJunkmanSlot_678730);
NFS_DIAGNOSTIC_CODE(0x00678730, nfs::attrib::BlendJunkmanSlot_678730);
