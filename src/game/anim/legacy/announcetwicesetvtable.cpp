#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"

namespace nfs::shape5 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// The fourth virtual is told about the first argument twice and the second
// once, and the answer is always true -- the original writes only the low byte
// of eax for it.
inline bool NFS_THISCALL AnnounceTwice(void* self, void* a, void* b) {
    void** vtable = *reinterpret_cast<void***>(self);
    reinterpret_cast<void (NFS_THISCALL *)(void*, void*, void*, void*)>(
        vtable[3])(self, a, a, b);
    return true;
}

// A constructor: an empty field, the table, and a kind.
template <auto Vtable, unsigned Value>
void* NFS_THISCALL ConstructKindAt(void* self) {
    At<unsigned>(self, 0x4) = 0u;
    At<unsigned>(self, 0x0) = Vtable.Address();
    At<unsigned>(self, 0x8) = Value;
    return self;
}

}  // namespace nfs::shape5

namespace {

NFS_BIND_CODE(0x0048fd80, nfs::shape5::AnnounceTwice);
NFS_DIAGNOSTIC_CODE(0x0048fd80, nfs::shape5::AnnounceTwice);
NFS_BIND_CODE(0x0048fda0, nfs::shape5::AnnounceTwice);
NFS_DIAGNOSTIC_CODE(0x0048fda0, nfs::shape5::AnnounceTwice);
NFS_BIND_CODE(0x00495940, nfs::shape5::AnnounceTwice);
NFS_DIAGNOSTIC_CODE(0x00495940, nfs::shape5::AnnounceTwice);
NFS_BIND_CODE(0x00495960, nfs::shape5::AnnounceTwice);
NFS_DIAGNOSTIC_CODE(0x00495960, nfs::shape5::AnnounceTwice);
NFS_BIND_CODE(0x004968a0, nfs::shape5::AnnounceTwice);
NFS_DIAGNOSTIC_CODE(0x004968a0, nfs::shape5::AnnounceTwice);
NFS_BIND_CODE(0x004968c0, nfs::shape5::AnnounceTwice);
NFS_DIAGNOSTIC_CODE(0x004968c0, nfs::shape5::AnnounceTwice);
NFS_BIND_CODE(0x00498d00, nfs::shape5::ConstructKindAt<NFS_COPY_LOCATION(rdata_00895908, 0x50), 0x4u>);
NFS_DIAGNOSTIC_CODE(0x00498d00, nfs::shape5::ConstructKindAt<NFS_COPY_LOCATION(rdata_00895908, 0x50), 0x4u>);

}  // namespace
