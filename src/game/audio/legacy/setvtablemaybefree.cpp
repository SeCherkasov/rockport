#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/original_data/location.h"
#include "game/audio/original_data/objects.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



namespace nfs::shape19 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// A deleting destructor of the plainest kind: the vtable is lowered to the base
// class and the block goes back only if the caller asked for it. The flag
// arrives in a four-byte slot of which the original reads one byte, so the upper
// three carry whatever the caller had in ecx; only the low bit means anything.
template <auto Vtable>
void* NFS_THISCALL SetVtableMaybeFree(void* self, unsigned flags) {
    At<unsigned>(self, 0) = Vtable.Address();
    if ((flags & 1u) != 0) {
        ::nfs::memory::runtime::Release(self);
    }
    return self;
}

template <unsigned Field, unsigned Extra, unsigned Target>
unsigned NFS_THISCALL CountAtOffsetVia(void* self) {
    return CodeAt<unsigned NFS_THISCALL(void*)>(Target)(
        At<unsigned char*>(self, Field) + Extra);
}

}  // namespace nfs::shape19

namespace {

NFS_BIND_CODE(0x0082beb0, nfs::shape19::SetVtableMaybeFree<NFS_COPY_LOCATION(rdata_008C5FD8, 0x68)>);
NFS_DIAGNOSTIC_CODE(0x0082beb0, nfs::shape19::SetVtableMaybeFree<NFS_COPY_LOCATION(rdata_008C5FD8, 0x68)>);
NFS_BIND_CODE(0x0082bfa0, nfs::shape19::SetVtableMaybeFree<NFS_COPY_LOCATION(rdata_008C5FD8, 0x68)>);
NFS_DIAGNOSTIC_CODE(0x0082bfa0, nfs::shape19::SetVtableMaybeFree<NFS_COPY_LOCATION(rdata_008C5FD8, 0x68)>);
NFS_BIND_CODE(0x006ff7b0, nfs::shape19::CountAtOffsetVia<0x2cu, 0x4u, 0x4b2580u>);
NFS_DIAGNOSTIC_CODE(0x006ff7b0, nfs::shape19::CountAtOffsetVia<0x2cu, 0x4u, 0x4b2580u>);

}  // namespace
