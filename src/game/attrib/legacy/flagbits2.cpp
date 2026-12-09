#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"
#include "game/attrib/vehicle/junkman_slot_table.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void* DefaultValuePtr(unsigned);
}  // namespace nfs::attrib
namespace nfs::sweep47 {
}  // namespace nfs::sweep47



// The clearing half of the flag-bit sweep: drop the two attributes the
// table names for a bit, then clear the bit in the flags word 0xCDC136E8.
// Belongs next to attrib/flagbits.cpp, whose SweepFlagBit_678530 reaches it
// through NFS_PASS_EAX_EDI_CDECL_R.

namespace nfs::attrib {
namespace {

template <class T>
inline T Read(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(base) + offset);
}

template <class T>
inline T Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x004596E0 (attrib/forwardkeyifwritable.cpp): drop one attribute of the
// handle, thiscall, `ret 4`.
// 0x00454810 Attrib::Instance::GetAttributePointer: thiscall, `ret 8`.
// 0x006269B0 Attrib::DefaultDataArea: cdecl, one word.
using Default677a80Fn = void*(unsigned size);

// 0x00677A80, 159 bytes. Nothing unless the owner owns its data (bit 0 of
// +0x10) and the table at 0x008F87A0 has a first entry (+0x08 of it at
// 0x008F87A8). The table is walked for the entry of `bit`, 0x1C bytes a
// step, stopping when the next entry's +0x08 is null. Found: the keys at
// +0x08 and +0x10 of the entry are dropped (0x004596E0); the flags word
// 0xCDC136E8 (0x00454810, or the default area 0x006269B0 of four bytes)
// with the bit (`shl` by cl) set gets its key dropped and the word without
// the bit written back (0x006760E0, one word from a frame slot). The bit in
// eax, the owner in edi, nothing on the stack; cdecl, bare `ret`; no
// caller reads eax.
void ClearFlagBitBody_677a80(unsigned bit, void* owner) {
    if ((Read<unsigned char>(owner, 0x10) & 0x1u) == 0) {
        return;
    }
    if (Global<void*>(JunkmanFirstPresenceAddress()) == nullptr) {
        return;
    }
    const unsigned char* entry =
        ::nfs::OpaqueAt<const unsigned char>(JunkmanSlotTableAddress());
    while (Read<unsigned>(entry, 0x0) != bit) {
        const void* const next = Read<const void*>(entry, 0x24);
        entry += 0x1c;
        if (next == nullptr) {
            return;
        }
    }
    ::nfs::attrib::CollectionHandle::RemoveAttributeIfWritable(
        reinterpret_cast<::nfs::attrib::CollectionHandle*>(owner),
                                             Read<unsigned>(entry, 0x8));
    ::nfs::attrib::CollectionHandle::RemoveAttributeIfWritable(
        reinterpret_cast<::nfs::attrib::CollectionHandle*>(owner),
                                             Read<unsigned>(entry, 0x10));
    const unsigned mask = 1u << (bit & 31u);
    const void* value =
        static_cast<const CollectionHandle*>(owner)->ValuePointer(0xcdc136e8u, 0);
    if (value == nullptr) {
        value = ::nfs::Named<Default677a80Fn>(&::nfs::attrib::DefaultValuePtr)(4);
    }
    const unsigned flags = *static_cast<const unsigned*>(value);
    if ((mask & flags) == 0) {
        return;
    }
    ::nfs::attrib::CollectionHandle::RemoveAttributeIfWritable(
        reinterpret_cast<::nfs::attrib::CollectionHandle*>(owner), 0xcdc136e8u);
    const unsigned cleared = flags & ~mask;
    CollectionHandle::WriteWords(
        static_cast<CollectionHandle*>(owner), 0xcdc136e8u, &cleared, 1);
}

NFS_TAKE_EAX_EDI_CDECL_R(0, void, ClearFlagBit_677a80,
                         ([[maybe_unused]] unsigned bit,
                          [[maybe_unused]] void* owner),
                         ClearFlagBitBody_677a80)

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00677a80, nfs::attrib::ClearFlagBit_677a80);
NFS_DIAGNOSTIC_CODE(0x00677a80, nfs::attrib::ClearFlagBit_677a80);
