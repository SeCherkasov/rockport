#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::shape5 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// A constructor: the table and three empty fields.
template <auto Vtable, unsigned A, unsigned B, unsigned C>
void* NFS_THISCALL ConstructAndClearThree(void* self) {
    At<unsigned>(self, 0) = Vtable.Address();
    At<unsigned>(self, A) = 0u;
    At<unsigned>(self, B) = 0u;
    At<unsigned>(self, C) = 0u;
    return self;
}

}  // namespace nfs::shape5

namespace {

NFS_BIND_CODE(0x0041bb90, nfs::shape5::ConstructAndClearThree<NFS_COPY_LOCATION(rdata_00890EC8, 0x18), 0x4u, 0x8u, 0xcu>);
NFS_DIAGNOSTIC_CODE(0x0041bb90, nfs::shape5::ConstructAndClearThree<NFS_COPY_LOCATION(rdata_00890EC8, 0x18), 0x4u, 0x8u, 0xcu>);
NFS_BIND_CODE(0x0041bc50, nfs::shape5::ConstructAndClearThree<NFS_COPY_LOCATION(rdata_00890EC8, 0x30), 0x4u, 0x8u, 0xcu>);
NFS_DIAGNOSTIC_CODE(0x0041bc50, nfs::shape5::ConstructAndClearThree<NFS_COPY_LOCATION(rdata_00890EC8, 0x30), 0x4u, 0x8u, 0xcu>);

}  // namespace
