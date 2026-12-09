#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"

namespace nfs::shape {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// cmp [esp+8],Key / jne / ds:Global -> [+Deep] -> [+Field] = Value / ret 0x14
template <unsigned Key, auto Global, unsigned Deep, unsigned Field,
          unsigned Value>
void NFS_STDCALL GlobalFieldSet(unsigned, unsigned key, unsigned, unsigned,
                                unsigned) {
    if (key != Key) {
        return;
    }
    void* object = *reinterpret_cast<void**>(Global.Address());
    At<unsigned>(At<void*>(object, Deep), Field) = Value;
}


}  // namespace nfs::shape

namespace {

NFS_BIND_CODE(0x0050f040, nfs::shape::GlobalFieldSet<0xc407210u, NFS_COPY_LOCATION(bss_0091CF90), 0x10u, 0x24u, 0x0u>);
NFS_DIAGNOSTIC_CODE(0x0050f040, nfs::shape::GlobalFieldSet<0xc407210u, NFS_COPY_LOCATION(bss_0091CF90), 0x10u, 0x24u, 0x0u>);
NFS_BIND_CODE(0x0050f060, nfs::shape::GlobalFieldSet<0xc407210u, NFS_COPY_LOCATION(bss_0091CF90), 0x10u, 0x24u, 0x1u>);
NFS_DIAGNOSTIC_CODE(0x0050f060, nfs::shape::GlobalFieldSet<0xc407210u, NFS_COPY_LOCATION(bss_0091CF90), 0x10u, 0x24u, 0x1u>);
NFS_BIND_CODE(0x0050f080, nfs::shape::GlobalFieldSet<0xc407210u, NFS_COPY_LOCATION(bss_0091CF90), 0x10u, 0x24u, 0x3u>);
NFS_DIAGNOSTIC_CODE(0x0050f080, nfs::shape::GlobalFieldSet<0xc407210u, NFS_COPY_LOCATION(bss_0091CF90), 0x10u, 0x24u, 0x3u>);
NFS_BIND_CODE(0x0050f0a0, nfs::shape::GlobalFieldSet<0xc407210u, NFS_COPY_LOCATION(bss_0091CF90), 0x10u, 0x24u, 0x4u>);
NFS_DIAGNOSTIC_CODE(0x0050f0a0, nfs::shape::GlobalFieldSet<0xc407210u, NFS_COPY_LOCATION(bss_0091CF90), 0x10u, 0x24u, 0x4u>);
NFS_BIND_CODE(0x0050f0c0, nfs::shape::GlobalFieldSet<0xc407210u, NFS_COPY_LOCATION(bss_0091CF90), 0x10u, 0x24u, 0x5u>);
NFS_DIAGNOSTIC_CODE(0x0050f0c0, nfs::shape::GlobalFieldSet<0xc407210u, NFS_COPY_LOCATION(bss_0091CF90), 0x10u, 0x24u, 0x5u>);
NFS_BIND_CODE(0x0050f0e0, nfs::shape::GlobalFieldSet<0xc407210u, NFS_COPY_LOCATION(bss_0091CF90), 0x10u, 0x24u, 0x6u>);
NFS_DIAGNOSTIC_CODE(0x0050f0e0, nfs::shape::GlobalFieldSet<0xc407210u, NFS_COPY_LOCATION(bss_0091CF90), 0x10u, 0x24u, 0x6u>);
NFS_BIND_CODE(0x0050f100, nfs::shape::GlobalFieldSet<0xc407210u, NFS_COPY_LOCATION(bss_0091CF90), 0x10u, 0x24u, 0x9u>);
NFS_DIAGNOSTIC_CODE(0x0050f100, nfs::shape::GlobalFieldSet<0xc407210u, NFS_COPY_LOCATION(bss_0091CF90), 0x10u, 0x24u, 0x9u>);
NFS_BIND_CODE(0x0050f140, nfs::shape::GlobalFieldSet<0xc407210u, NFS_COPY_LOCATION(bss_0091CF90), 0x10u, 0x24u, 0x8u>);
NFS_DIAGNOSTIC_CODE(0x0050f140, nfs::shape::GlobalFieldSet<0xc407210u, NFS_COPY_LOCATION(bss_0091CF90), 0x10u, 0x24u, 0x8u>);

}  // namespace
