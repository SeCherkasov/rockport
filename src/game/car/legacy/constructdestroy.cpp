#include "game/init/original_data/objects.h"
#include "game/message/events/event_record_storage.h"
#include "game/attrib/legacy/behavior.h"
#include "game/sim/object.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/car/effects/effects.h"
#include "game/sim/effect.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"
#include "game/memory/legacy/memory.h"

namespace nfs::sim {
}  // namespace nfs::sim

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
void* BumpAllocate(unsigned size);
}  // namespace nfs::memory
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl

namespace nfs::car {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

using Ask67eca0Fn = bool NFS_THISCALL(void* self);

// 0x0068BB60, 118 bytes. Collision flags of a body: 0 unless slot +0x10 of
// the sub-object at +0x08 answers true. Otherwise 0x40, or 0x50 when the
// kind (slot +0x04 of the object slot +0x04 answers, asked afresh each time)
// is 3; kind 4 adds 0x10000 and then 4 or 8 as slot +0x24 of that object
// answered true or not; any other kind adds 4 only on true. Thiscall, bare
// `ret`.
using Object68bb60Fn = void* NFS_THISCALL(void* self);
using Kind68bb60Fn = int NFS_THISCALL(void* self);

unsigned NFS_THISCALL Flags_68bb60(void* self) {
    void* const sub = static_cast<unsigned char*>(self) + 8;
    if (!Slot<Ask67eca0Fn>(sub, 0x10)(sub)) {
        return 0;
    }
    void* object = Slot<Object68bb60Fn>(self, 0x04)(self);
    const bool solid = Slot<Ask67eca0Fn>(object, 0x24)(object);
    unsigned flags = 0x40;
    object = Slot<Object68bb60Fn>(self, 0x04)(self);
    if (Slot<Kind68bb60Fn>(object, 0x04)(object) == 3) {
        flags = 0x50;
    }
    object = Slot<Object68bb60Fn>(self, 0x04)(self);
    if (Slot<Kind68bb60Fn>(object, 0x04)(object) == 4) {
        flags |= 0x10000;
        return flags | (solid ? 4u : 8u);
    }
    if (solid) {
        flags |= 4;
    }
    return flags;
}
using Plain67be90Fn = void NFS_THISCALL(void* self);
// 0x005D59E0 and 0x006EE930 answer in eax; the named seats drop it.
using Tear5d59e0Fn = void* NFS_THISCALL(void* self);

// 0x00696A90, 124 bytes. Constructor of a 16-byte-record array view: count
// (u16) at +0xC, flags (u16) at +0xE cleared, +0x10 from word +4 of the
// first argument, +0x14 the fourth. With the borrow byte set the records
// are referenced in place at +8; otherwise a gFastMem block of count * 16
// bytes (tag 0x008AB364) receives a DWORD+BYTE copy and flag bit 0x2 marks
// it owned. Answers this. Thiscall, `ret 0x14`.
void* NFS_THISCALL Construct_696a90(void* self, const void* owner,
                                    const void* records,
                                    unsigned short count, unsigned extra,
                                    unsigned char borrow) {
    At<unsigned short>(self, 0xC) = count;
    At<void*>(self, 0x8) = nullptr;
    At<unsigned short>(self, 0xE) = 0;
    At<unsigned>(self, 0x10) = At<unsigned>(const_cast<void*>(owner), 4);
    At<unsigned>(self, 0x14) = extra;
    if (borrow != 0) {
        At<const void*>(self, 0x8) = records;
        return self;
    }
    void* const block = ::nfs::memory::FastMemAlloc(
        ::nfs::memory::kFastMem,
        static_cast<unsigned>(At<unsigned short>(self, 0xC)) << 4,
        reinterpret_cast<const char*>(NFS_AT(rdata_008AB364)));
    const unsigned bytes = static_cast<unsigned>(
        At<unsigned short>(self, 0xC)) << 4;
    At<void*>(self, 0x8) = block;
    ::nfs::CopyBlock(block, records, bytes);
    At<unsigned char>(self, 0xE) |= 0x2;
    return self;
}

// 0x006A06E0, 128 bytes. Engine blow-up, once: false when byte +0x12C is
// already set; otherwise +0x130 is cleared, the byte set, and an
// EEngineBlown event (0x00627400 allocates 0xC bytes, 0x00621B60
// `ret 0x4`) raised with [[-0x44]+8]; answers true. This is an inner base
// (the owner sits at -0x44). Thiscall, bare `ret`.
using New6a06e0Fn = void*(unsigned size);

// 0x0069C540, 276 bytes. Vehicle destruction, once: nothing unless the
// damage level +0x3C is below 1.0 (mask 0x5 with `jp` at 0x0069C567, so
// an unordered level also does nothing). When slot +0x2C of the part at
// -0x4C answers true, all ten 3-bit zone states of +0x4C become 6 (the
// original rewrites the word field by field with no read in between; bits
// 30-31 survive). Then +0x3C becomes 1.0 and an EVehicleDestroyed event
// (0x00627400 allocates 0xC bytes, 0x00625970 `ret 0x4`) is raised with
// [[-0x18]+8]. This is an inner base. Thiscall, bare `ret`.
void NFS_THISCALL Destroy_69c540(void* self) {
    unsigned char* const bytes = static_cast<unsigned char*>(self);
    if (!(At<float>(self, 0x3c) < 1.0f)) {
        return;
    }
    void* const part = bytes - 0x4c;
    if (Slot<Ask67eca0Fn>(part, 0x2c)(part)) {
        At<unsigned>(self, 0x4c) =
            (At<unsigned>(self, 0x4c) & 0xc0000000u) | 0x36db6db6u;
    }
    At<unsigned>(self, 0x3c) = 0x3f800000u;
    void* const event = ::nfs::Named<New6a06e0Fn>(&::nfs::memory::BumpAllocate)(0xc);
    if (event != nullptr) {
        void* const owner = *reinterpret_cast<void**>(bytes - 0x18);
        ::nfs::message::EventRecordStorage::InitializeOne(
            event,
            NFS_AT_INT(rdata_008A76C4, __builtin_offsetof(::nfs::copy::Rdata_008A76C4, field_0C)),
            reinterpret_cast<void*>(At<unsigned>(owner, 8)));
    }
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0068bb60, nfs::car::Flags_68bb60);
NFS_DIAGNOSTIC_CODE(0x0068bb60, nfs::car::Flags_68bb60);
NFS_BIND_CODE(0x00696a90, nfs::car::Construct_696a90);
NFS_DIAGNOSTIC_CODE(0x00696a90, nfs::car::Construct_696a90);
NFS_BIND_CODE(0x0069c540, nfs::car::Destroy_69c540);
NFS_DIAGNOSTIC_CODE(0x0069c540, nfs::car::Destroy_69c540);
