#include "core/hook.h"
#include "core/original.h"

namespace nfs::shape {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// (end - begin) / Stride, and zero while begin is still null. The divisor is
// read back out of the magic constant and the shift the original divides by.
template <unsigned Begin, unsigned End, unsigned Stride>
int NFS_THISCALL SizeOfRange(void* self) {
    int begin = At<int>(self, Begin);
    if (begin == 0) {
        return 0;
    }
    return (At<int>(self, End) - begin) / static_cast<int>(Stride);
}

}  // namespace nfs::shape

namespace {

NFS_BIND_CODE(0x0040bb10, nfs::shape::SizeOfRange<0x4u, 0x8u, 0xcu>);
NFS_DIAGNOSTIC_CODE(0x0040bb10, nfs::shape::SizeOfRange<0x4u, 0x8u, 0xcu>);
NFS_BIND_CODE(0x0040bbc0, nfs::shape::SizeOfRange<0x4u, 0x8u, 0xcu>);
NFS_DIAGNOSTIC_CODE(0x0040bbc0, nfs::shape::SizeOfRange<0x4u, 0x8u, 0xcu>);
NFS_BIND_CODE(0x004b68c0, nfs::shape::SizeOfRange<0x4u, 0x8u, 0x2cu>);
NFS_DIAGNOSTIC_CODE(0x004b68c0, nfs::shape::SizeOfRange<0x4u, 0x8u, 0x2cu>);
NFS_BIND_CODE(0x00654b80, nfs::shape::SizeOfRange<0x4u, 0x8u, 0x24u>);
NFS_DIAGNOSTIC_CODE(0x00654b80, nfs::shape::SizeOfRange<0x4u, 0x8u, 0x24u>);
NFS_BIND_CODE(0x00694e60, nfs::shape::SizeOfRange<0x4u, 0x8u, 0x28u>);
NFS_DIAGNOSTIC_CODE(0x00694e60, nfs::shape::SizeOfRange<0x4u, 0x8u, 0x28u>);
NFS_BIND_CODE(0x006cc1d0, nfs::shape::SizeOfRange<0x4u, 0x8u, 0xcu>);
NFS_DIAGNOSTIC_CODE(0x006cc1d0, nfs::shape::SizeOfRange<0x4u, 0x8u, 0xcu>);
NFS_BIND_CODE(0x00769710, nfs::shape::SizeOfRange<0x4u, 0x8u, 0x30u>);
NFS_DIAGNOSTIC_CODE(0x00769710, nfs::shape::SizeOfRange<0x4u, 0x8u, 0x30u>);

}  // namespace
