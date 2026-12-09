#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "game/message/original_data/objects.h"

namespace nfs::shape5 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// Three arguments into three fields, with the size and the table written in
// between them -- a constructor with the fields in the order the compiler chose.
template <auto Vtable>
void* NFS_THISCALL ConstructFive(void* self, void* a, void* b, void* c) {
    At<void*>(self, 0x8) = a;
    At<unsigned>(self, 0x4) = 0x20u;
    At<unsigned>(self, 0x0) = Vtable.Address();
    At<void*>(self, 0xc) = b;
    At<void*>(self, 0x10) = c;
    return self;
}

}  // namespace nfs::shape5

namespace {

NFS_BIND_CODE(0x00621120, nfs::shape5::ConstructFive<NFS_COPY_LOCATION(rdata_008A6948, 0x10)>);
NFS_DIAGNOSTIC_CODE(0x00621120, nfs::shape5::ConstructFive<NFS_COPY_LOCATION(rdata_008A6948, 0x10)>);
NFS_BIND_CODE(0x006217e0, nfs::shape5::ConstructFive<NFS_COPY_LOCATION(rdata_008A6A94, 0x10)>);
NFS_DIAGNOSTIC_CODE(0x006217e0, nfs::shape5::ConstructFive<NFS_COPY_LOCATION(rdata_008A6A94, 0x10)>);

}  // namespace
