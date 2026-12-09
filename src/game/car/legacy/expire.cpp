#include "game/message/events/event_record_storage.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
void* BumpAllocate(unsigned size);
}  // namespace nfs::memory



// Expire, zPhysics.obj.

namespace nfs::car {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

inline float Constant(unsigned address) {
    return *::nfs::OpaqueAt<const float>(address);
}

}  // namespace

// 0x006700E0. The countdown at +0xB4 running out, once.
//
// Nothing happens while the countdown is still positive. When it has run out
// the flag at +0x94 decides: raised, both the countdown and the amount at
// +0xB8 are cleared and that is all; clear, and with something left at +0xB8,
// the countdown is reset to four and a half and a sixteen byte record is
// taken from the bump allocator at 0x00627400 and filled in.
//
// The record is built out of two words: the one at +0xB8 and the one at
// **minus** 0x78 from this pointer. That negative offset is not a mistake --
// this is a base sub-object, and the field belongs to the whole object in
// front of it.
//
// The countdown and the amount are written as words rather than as floats:
// both are read as floats above, and strict aliasing would let those loads
// move across the stores.
void NFS_THISCALL Expire_6700e0(void* self) {
    if (At<unsigned>(self, 0x48) == 0u) {
        return;
    }
    if (At<float>(self, 0xb4) > Constant(NFS_AT_INT(sharedFloatZero))) {
        return;
    }

    if (At<unsigned>(self, 0x94) != 0u) {
        ::nfs::StoreWord(self, 0xb4, 0u);
        ::nfs::StoreWord(self, 0xb8, 0u);
        return;
    }

    if (!(At<float>(self, 0xb8) > Constant(NFS_AT_INT(sharedFloatZero)))) {
        return;
    }

    ::nfs::StoreWord(self, 0xb4, 0x40900000u);
    void* const record = ::nfs::Named<void*(unsigned)>(&::nfs::memory::BumpAllocate)(0x10u);
    if (record == nullptr) {
        return;
    }

    const unsigned owner = *reinterpret_cast<const unsigned*>(
        static_cast<const unsigned char*>(self) - 0x78);
    ::nfs::message::EventRecordStorage::InitializeTwo(
        record,
        NFS_AT_INT(rdata_008A7118, __builtin_offsetof(::nfs::copy::Rdata_008A7118, field_08)),
        reinterpret_cast<void*>(owner),
        reinterpret_cast<void*>(At<unsigned>(self, 0xb8)));
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006700e0, nfs::car::Expire_6700e0);
NFS_DIAGNOSTIC_CODE(0x006700e0, nfs::car::Expire_6700e0);
