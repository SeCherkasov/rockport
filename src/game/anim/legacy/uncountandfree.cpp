#include "game/anim/directory/directory.h"
#include "game/memory/pools/objpool.h"
#include "core/original_data/location.h"
#include "game/anim/original_data/objects.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::shape18 {

// One block handed back to its pool, with the count of live ones brought down
// by one first. The count is stored before the free, as the original stores it.
template <auto Counter, auto Object>
void UncountAndFree(void* block) {
    --*reinterpret_cast<int*>(Counter.Address());
    ::nfs::memory::ObjPool::ReleaseObjectTo(
        *reinterpret_cast<::nfs::memory::ObjPool**>(Object.Address()), block);
}

// A destructor, and the block behind it handed back to its pool if the caller
// asked for that. The count of live ones comes down with it. The object comes
// back whether it was freed or not, which is what the original does.
template <unsigned Destructor, auto Counter, auto Object>
void* NFS_THISCALL DestroyThenFreeCounted(void* self, unsigned char flags) {
    CodeAt<void NFS_THISCALL(void*)>(Destructor)(self);
    if ((flags & 1u) != 0) {
        --*reinterpret_cast<int*>(Counter.Address());
        ::nfs::memory::ObjPool::ReleaseObjectTo(
            *reinterpret_cast<::nfs::memory::ObjPool**>(Object.Address()), self);
    }
    return self;
}

}  // namespace nfs::shape18

namespace {

NFS_BIND_CODE(0x00446b70, nfs::shape18::UncountAndFree<NFS_COPY_LOCATION(data_0090D9F0), ::nfs::anim::DirectoryPoolSlot<0>{}>);
NFS_DIAGNOSTIC_CODE(0x00446b70, nfs::shape18::UncountAndFree<
    NFS_COPY_LOCATION(data_0090D9F0), ::nfs::anim::DirectoryPoolSlot<0>{}>);
NFS_BIND_CODE(0x00446be0, nfs::shape18::UncountAndFree<
    NFS_COPY_LOCATION(data_0090D9F8), ::nfs::anim::DirectoryPoolSlot<1>{}>);
NFS_DIAGNOSTIC_CODE(0x00446be0, nfs::shape18::UncountAndFree<
    NFS_COPY_LOCATION(data_0090D9F8), ::nfs::anim::DirectoryPoolSlot<1>{}>);
NFS_BIND_CODE(0x00447d30, nfs::shape18::UncountAndFree<
    NFS_COPY_LOCATION(data_0090DA8C), ::nfs::anim::DirectoryPoolSlot<3>{}>);
NFS_DIAGNOSTIC_CODE(0x00447d30, nfs::shape18::UncountAndFree<
    NFS_COPY_LOCATION(data_0090DA8C), ::nfs::anim::DirectoryPoolSlot<3>{}>);
NFS_BIND_CODE(0x004483c0, nfs::shape18::UncountAndFree<
    NFS_COPY_LOCATION(data_0090DA94), ::nfs::anim::DirectoryPoolSlot<4>{}>);
NFS_DIAGNOSTIC_CODE(0x004483c0, nfs::shape18::UncountAndFree<
    NFS_COPY_LOCATION(data_0090DA94), ::nfs::anim::DirectoryPoolSlot<4>{}>);
NFS_BIND_CODE(0x0044df20, nfs::shape18::DestroyThenFreeCounted<0x44d450u, NFS_COPY_LOCATION(data_0090DA8C), ::nfs::anim::DirectoryPoolSlot<3>{}>);
NFS_DIAGNOSTIC_CODE(0x0044df20, nfs::shape18::DestroyThenFreeCounted<0x44d450u, NFS_COPY_LOCATION(data_0090DA8C), ::nfs::anim::DirectoryPoolSlot<3>{}>);

}  // namespace
