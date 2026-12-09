#include "core/original_data/shared/objects.h"
#include "game/message/events/event_record_storage.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
void* BumpAllocate(unsigned size);
}  // namespace nfs::memory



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

// 0x0069C730, 149 bytes. Puncture of tyre `index` on a damage part (this
// is an inner base: the owner sits at -0x84 and the vehicle at -0x70):
// only for index < 4 and a clear byte +0x1C+index; the byte is set, the
// float +0xC+4*index becomes 180.0 with run-flat tyres (0x0066BC00, cdecl,
// on the answer of slot +0x48 of [-0x70]) and 0.5 otherwise, and an
// ETirePunctured event (0x00627400 allocates 0x10 bytes, 0x00625790
// `ret 0x8`) is raised with [[-0x84]+8] and the index. Thiscall, `ret 0x4`.
using Info69c730Fn = void* NFS_THISCALL(void* self);
using Runflat69c730Fn = bool(void* info);
using New69c730Fn = void*(unsigned size);

void NFS_THISCALL Puncture_69c730(void* self, unsigned index) {
    unsigned char* const bytes = static_cast<unsigned char*>(self);
    if (index >= 4 || bytes[0x1c + index] != 0) {
        return;
    }
    bytes[0x1c + index] = 1;
    void* const vehicle = *reinterpret_cast<void**>(bytes - 0x70);
    void* const info = Slot<Info69c730Fn>(vehicle, 0x48)(vehicle);
    if (::nfs::CodeAt<Runflat69c730Fn>(0x0066bc00u)(info)) {
        At<unsigned>(self, 0xc + index * 4) = 0x43340000u;
    } else {
        At<unsigned>(self, 0xc + index * 4) = 0x3f000000u;
    }
    void* const event = ::nfs::Named<New69c730Fn>(&::nfs::memory::BumpAllocate)(0x10);
    if (event == nullptr) {
        return;
    }
    void* const owner = *reinterpret_cast<void**>(bytes - 0x84);
    ::nfs::message::EventRecordStorage::InitializeTwo(
        event,
        NFS_AT_INT(rdata_008A7664, __builtin_offsetof(::nfs::copy::Rdata_008A7664, field_0C)),
        reinterpret_cast<void*>(At<unsigned>(owner, 8)),
        reinterpret_cast<void*>(index));
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0069c730, nfs::car::Puncture_69c730);
NFS_DIAGNOSTIC_CODE(0x0069c730, nfs::car::Puncture_69c730);
