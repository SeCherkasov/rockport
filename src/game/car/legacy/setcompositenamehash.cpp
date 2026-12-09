#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/memory/allocation/heap.h"
#include "game/string/string.h"
#include "game/frontend/legacy/rideinfo.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// SetCompositeNameHash, zWorld.obj.

namespace nfs::sweep41 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(self) + offset);
}

template <class T>
T Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

const char* Text(unsigned address) { return ::nfs::OpaqueAt<const char>(address); }

}  // namespace

// 0x00747F10, thiscall, `ret 0x4`. RideInfo::SetCompositeNameHash -- the name
// is from data/symbols.txt.
//
// A slot index picks a class byte at +7 -- one for 1 to 4, two for 5 to 0x0C,
// zero otherwise -- and then three names are formatted into one 0x40-byte
// buffer in turn and hashed into +0x3C, +0x40 and +0x44.
//
// The first hash is kept only when a byte in the table at 0x009B09D8 says so.
// The original does that with `neg`/`sbb`/`and`, which is the hash anded with
// nought or all ones: a conditional in the bytes, not a multiply.
void NFS_THISCALL SetCompositeNameHash(void* self, int slot) {
    auto* const ride = static_cast<::nfs::frontend::RideInfo*>(self);
    if (slot >= 1 && slot <= 4) {
        ride->field_7 = 1;
    } else if (slot >= 5 && slot <= 0xc) {
        ride->field_7 = 2;
    } else {
        ride->field_7 = 0;
    }

    char name[0x40];

    ::nfs::str::Format(name, Text(NFS_AT_INT(rdata_008B4C0C)), slot);
    const unsigned skin = ::nfs::str::Hash(name);
    const unsigned char* const table = Global<const unsigned char*>(NFS_AT(bss_009B09D8));
    const unsigned char present = table[static_cast<int>(ride->field_0) * 0xd0 + 0xc7];
    ride->field_3c = present != 0 ? skin : 0u;

    ::nfs::str::Format(name, Text(NFS_AT_INT(rdata_008B4BFC)), slot);
    ride->field_40 = ::nfs::str::Hash(name);

    ::nfs::str::Format(name, Text(NFS_AT_INT(rdata_008B4BEC)), slot);
    ride->field_44 = ::nfs::str::Hash(name);
}

}  // namespace nfs::sweep41

NFS_BIND_CODE(0x00747f10, nfs::sweep41::SetCompositeNameHash);
NFS_DIAGNOSTIC_CODE(0x00747f10, nfs::sweep41::SetCompositeNameHash);
