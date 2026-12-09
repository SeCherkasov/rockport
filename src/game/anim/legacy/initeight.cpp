#include "core/hook.h"
#include "core/original_data/location.h"
#include "game/anim/original_data/objects.h"
#include "core/original.h"

namespace nfs::shape {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// seven fields, the head and one more field
template <unsigned O1, unsigned O2, unsigned O3, unsigned V3, unsigned O4,
          unsigned O5, unsigned O6, unsigned O7, auto Head, unsigned O8,
          unsigned V8>
void* NFS_THISCALL InitEight(void* self) {
    At<unsigned>(self, O1) = 0u;
    At<unsigned>(self, O2) = 0u;
    At<unsigned>(self, O3) = V3;
    At<unsigned>(self, O4) = 0u;
    At<unsigned>(self, O5) = 0u;
    At<unsigned>(self, O6) = 0u;
    At<unsigned>(self, O7) = 0u;
    At<unsigned>(self, 0) = Head.Address();
    At<unsigned>(self, O8) = V8;
    return self;
}

}  // namespace nfs::shape

namespace {

NFS_BIND_CODE(0x004a8850, nfs::shape::InitEight<0x4u, 0xcu, 0x10u, 0xffffffffu, 0x14u, 0x18u, 0x1cu, 0x20u, NFS_COPY_LOCATION(rdata_008960E8), 0x8u, 0xcu>);
NFS_DIAGNOSTIC_CODE(0x004a8850, nfs::shape::InitEight<0x4u, 0xcu, 0x10u, 0xffffffffu, 0x14u, 0x18u, 0x1cu, 0x20u, NFS_COPY_LOCATION(rdata_008960E8), 0x8u, 0xcu>);
NFS_BIND_CODE(0x004a8880, nfs::shape::InitEight<0x4u, 0xcu, 0x10u, 0xffffffffu, 0x14u, 0x18u, 0x1cu, 0x20u, NFS_COPY_LOCATION(rdata_00896138), 0x8u, 0xdu>);
NFS_DIAGNOSTIC_CODE(0x004a8880, nfs::shape::InitEight<0x4u, 0xcu, 0x10u, 0xffffffffu, 0x14u, 0x18u, 0x1cu, 0x20u, NFS_COPY_LOCATION(rdata_00896138), 0x8u, 0xdu>);

}  // namespace
