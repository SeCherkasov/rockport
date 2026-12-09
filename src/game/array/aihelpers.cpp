#include "core/fill.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "core/hook.h"
#include "core/original.h"

// Bodies of zAI.obj that have no file of their own yet.

namespace nfs::leaf {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// mov DWORD PTR [ecx],V / ret -- the vtable store alone
template <auto V>
void NFS_THISCALL StoreHead(void* self) {
    At<unsigned>(self, 0) = V.Address();
}

}  // namespace nfs::leaf

NFS_BIND_CODE(0x00451770, nfs::leaf::StoreHead<NFS_COPY_LOCATION(rdata_00893C2C, 0x10)>);
NFS_DIAGNOSTIC_CODE(0x00451770, nfs::leaf::StoreHead<NFS_COPY_LOCATION(rdata_00893C2C, 0x10)>);
