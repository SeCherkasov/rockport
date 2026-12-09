#include "core/hook.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "core/original.h"

namespace nfs::shape {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// a half-word, five words, a byte, two globals, one more field and the head
template <unsigned Word, unsigned O1, unsigned O2, unsigned O3, unsigned O4,
          unsigned O5, unsigned Byte, auto G1, auto G2, unsigned O6,
          auto Head>
void* NFS_THISCALL ClearAllAndGlobals(void* self) {
    At<unsigned short>(self, Word) = 0u;
    At<unsigned>(self, O1) = 0u;
    At<unsigned>(self, O2) = 0u;
    At<unsigned>(self, O3) = 0u;
    At<unsigned>(self, O4) = 0u;
    At<unsigned>(self, O5) = 0u;
    At<unsigned char>(self, Byte) = 0u;
    *reinterpret_cast<unsigned*>(G1.Address()) = 0u;
    *reinterpret_cast<unsigned*>(G2.Address()) = 0u;
    At<unsigned>(self, O6) = 0u;
    At<unsigned>(self, 0) = Head.Address();
    return self;
}

}  // namespace nfs::shape

namespace {

NFS_BIND_CODE(0x004f63f0, nfs::shape::ClearAllAndGlobals<0x1cu, 0x18u, 0x14u, 0xcu, 0x10u, 0x4u, 0x8u, NFS_COPY_LOCATION(bss_009142D8), NFS_COPY_LOCATION(bss_009142DC), 0x24u, NFS_COPY_LOCATION(rdata_00899664, 0x108)>);
NFS_DIAGNOSTIC_CODE(0x004f63f0, nfs::shape::ClearAllAndGlobals<0x1cu, 0x18u, 0x14u, 0xcu, 0x10u, 0x4u, 0x8u, NFS_COPY_LOCATION(bss_009142D8), NFS_COPY_LOCATION(bss_009142DC), 0x24u, NFS_COPY_LOCATION(rdata_00899664, 0x108)>);
NFS_BIND_CODE(0x004f6570, nfs::shape::ClearAllAndGlobals<0x1cu, 0x18u, 0x14u, 0xcu, 0x10u, 0x4u, 0x8u, NFS_COPY_LOCATION(bss_009142D8), NFS_COPY_LOCATION(bss_009142DC), 0x24u, NFS_COPY_LOCATION(rdata_00899664, 0x170)>);
NFS_DIAGNOSTIC_CODE(0x004f6570, nfs::shape::ClearAllAndGlobals<0x1cu, 0x18u, 0x14u, 0xcu, 0x10u, 0x4u, 0x8u, NFS_COPY_LOCATION(bss_009142D8), NFS_COPY_LOCATION(bss_009142DC), 0x24u, NFS_COPY_LOCATION(rdata_00899664, 0x170)>);

}  // namespace
