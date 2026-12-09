#include "game/attrib/vehicle/junkman_slot_operations.h"
#include "core/original_data/shared/objects.h"
#include "game/attrib/vehicle/junkman_slot_table.h"
#include "game/attrib/instances/attrib.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void* DefaultValuePtr(unsigned);
}  // namespace nfs::attrib



// A bit of one attribute, and the sweep that clears it.
//
// The attribute is 0xCDC136E8, one word of flags on a collection, and a bit
// number picks one of its thirty-two bits. The table at 0x008F87A0 is what
// turns a bit number into the work that has to be done when that bit is found:
// twenty-eight bytes to an entry, the bit number at zero, and three further
// words this band reads at +0x08, +0x10 and +0x24. An entry whose word at
// +0x08 is null ends the table, which is why the walk tests the NEXT entry's
// +0x08 -- 0x008F87A8 is the first entry's -- to decide whether to carry on.

namespace nfs::attrib {
namespace {

template <class T>
inline T At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(base) + offset);
}

template <class T>
inline T Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00454810 and 0x006269B0, both ours.
using DefaultValueFn = void*(unsigned size);

// 0x00678150: cdecl, two stack arguments, bare `ret`.
using ApplyFn = void(void* owner, unsigned bit);

// The one attribute this file is about, and the table that describes its bits.
inline constexpr unsigned kFlagsKey = 0xcdc136e8u;
inline constexpr unsigned kTableStride = 0x1cu;

}  // namespace

// 0x0066B8B0, cdecl, two stack arguments, bare `ret`.
//
// Is one bit of the flags word set? The owner goes into ecx at the first
// instruction, so nothing arrives in a register; the shift is `shl edx,cl`,
// which takes the bit number five bits at a time, and the mask below says so
// rather than leaving a shift the language calls undefined past thirty-one.
bool ReadFlagBit_66b8b0(void* owner, unsigned bit) {
    const void* value =
        static_cast<const CollectionHandle*>(owner)->ValuePointer(kFlagsKey, 0);
    if (value == nullptr) {
        value = ::nfs::Named<DefaultValueFn>(&::nfs::attrib::DefaultValuePtr)(4);
    }
    return (*static_cast<const unsigned*>(value) & (1u << (bit & 31u))) != 0;
}

namespace {

// 0x00677A80, not restored, and reached only from here. It takes the bit
// number in eax and the owner in edi and nothing at all on the stack, which no
// C++ declaration can say; the thunk from preserve.h lays both down in front
// of the call. Its answer is not read at the one call site, so it is void.
NFS_PASS_EAX_EDI_CDECL_R(0, void, ClearBitAndAct_677a80,
                         ([[maybe_unused]] unsigned bit,
                          [[maybe_unused]] void* owner),
                         0x00677a80u)

}  // namespace

// 0x00678530, cdecl, two stack arguments, bare `ret`.
//
// Everything here is a guard in front of two pieces of work, and the order the
// guards are asked in is the order the original asks them:
//
//   the owner has to own its data (0x00678535) -- a handle that does not is
//   left alone entirely;
//   0x00672D30 has to answer non-nought for this bit;
//   the table has to have an entry for this bit, and that entry has to carry
//   work at +0x08.
//
// Only then is the bit read, and it is read BEFORE 0x00677A80 runs, because
// that one clears it: the answer kept in bl across the call at 0x00678587 is
// what decides whether 0x00678150 runs afterwards, and asking again would ask
// a bit that is no longer there.
void SweepFlagBit_678530(void* owner, unsigned bit) {
    if ((At<unsigned char>(owner, 0x10) & kHandleFlagOwnsData) == 0) {
        return;
    }
    if (::nfs::attrib::JunkmanSlotOperations::ReadLevel(owner, bit) == 0) {
        return;
    }
    if (Global<void*>(JunkmanFirstPresenceAddress()) == nullptr) {
        return;
    }

    const unsigned char* entry = ::nfs::OpaqueAt<const unsigned char>(JunkmanSlotTableAddress());
    while (At<unsigned>(entry, 0x00) != bit) {
        // 0x00678564. The word read is the NEXT entry's +0x08: the step comes
        // after the load, and 0x24 less 0x1c is 0x08.
        const void* const next_work = At<void*>(entry, 0x24);
        entry += kTableStride;
        if (next_work == nullptr) {
            return;
        }
    }

    if (At<void*>(entry, 0x08) == nullptr) {
        return;
    }

    const bool was_set = ReadFlagBit_66b8b0(owner, bit);
    ClearBitAndAct_677a80(bit, owner);
    if (was_set) {
        ::nfs::CodeAt<ApplyFn>(0x00678150u)(owner, bit);
    }
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0066b8b0, nfs::attrib::ReadFlagBit_66b8b0);
NFS_DIAGNOSTIC_CODE(0x0066b8b0, nfs::attrib::ReadFlagBit_66b8b0);
NFS_BIND_CODE(0x00678530, nfs::attrib::SweepFlagBit_678530);
NFS_DIAGNOSTIC_CODE(0x00678530, nfs::attrib::SweepFlagBit_678530);
