#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::leaf {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// cdecl(object, first, second): two fields written in order
template <unsigned O1, unsigned O2>
void StoreTwoInto(void* object, unsigned first, unsigned second) {
    At<unsigned>(object, O1) = first;
    At<unsigned>(object, O2) = second;
}

}  // namespace nfs::leaf

NFS_BIND_CODE(0x008487f0, nfs::leaf::StoreTwoInto<0x8d4u, 0x8d0u>);
NFS_DIAGNOSTIC_CODE(0x008487f0, nfs::leaf::StoreTwoInto<0x8d4u, 0x8d0u>);
NFS_BIND_CODE(0x00848810, nfs::leaf::StoreTwoInto<0x8f4u, 0x8f8u>);
NFS_DIAGNOSTIC_CODE(0x00848810, nfs::leaf::StoreTwoInto<0x8f4u, 0x8f8u>);
NFS_BIND_CODE(0x00848830, nfs::leaf::StoreTwoInto<0x8ecu, 0x8f0u>);
NFS_DIAGNOSTIC_CODE(0x00848830, nfs::leaf::StoreTwoInto<0x8ecu, 0x8f0u>);
