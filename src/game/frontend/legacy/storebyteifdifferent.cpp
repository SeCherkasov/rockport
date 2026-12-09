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

// One reference is let go. The count is written back before the test, and the
// answer is the count itself while it is still positive.
template <unsigned Field, unsigned Slot>
unsigned NFS_THISCALL ReleaseRef(void* self) {
    int left = At<int>(self, Field) - 1;
    At<int>(self, Field) = left;
    if (left > 0) {
        return static_cast<unsigned>(left);
    }
    void** vtable = *reinterpret_cast<void***>(self);
    reinterpret_cast<void (NFS_THISCALL *)(void*, unsigned)>(
        vtable[Slot / 4])(self, 1u);
    return 0u;
}

// The byte is written only when it differs. Whoever wrote this meant the write
// itself to be rare, not the value to be checked.
template <unsigned Field>
void NFS_THISCALL StoreByteIfDifferent(void* self, unsigned char value) {
    if (At<unsigned char>(self, Field) != value) {
        At<unsigned char>(self, Field) = value;
    }
}

}  // namespace nfs::shape5

namespace {

NFS_BIND_CODE(0x00526370, nfs::shape5::ReleaseRef<0x20u, 0x14u>);
NFS_DIAGNOSTIC_CODE(0x00526370, nfs::shape5::ReleaseRef<0x20u, 0x14u>);
NFS_BIND_CODE(0x00568c80, nfs::shape5::StoreByteIfDifferent<0x8u>);
NFS_DIAGNOSTIC_CODE(0x00568c80, nfs::shape5::StoreByteIfDifferent<0x8u>);
NFS_BIND_CODE(0x00568c90, nfs::shape5::StoreByteIfDifferent<0x9u>);
NFS_DIAGNOSTIC_CODE(0x00568c90, nfs::shape5::StoreByteIfDifferent<0x9u>);
NFS_BIND_CODE(0x00568ce0, nfs::shape5::StoreByteIfDifferent<0x18u>);
NFS_DIAGNOSTIC_CODE(0x00568ce0, nfs::shape5::StoreByteIfDifferent<0x18u>);
NFS_BIND_CODE(0x00568e90, nfs::shape5::StoreByteIfDifferent<0x38u>);
NFS_DIAGNOSTIC_CODE(0x00568e90, nfs::shape5::StoreByteIfDifferent<0x38u>);

}  // namespace
