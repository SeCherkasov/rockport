#include "game/anim/directory/directory.h"
#include "game/memory/pools/slotpool.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "game/anim/original_data/objects.h"
#include "game/memory/legacy/memory.h"

namespace nfs::memory {
}  // namespace nfs::memory

namespace nfs::shape16 {

// A counter raised by one, a high-water mark raised with it, and then a fixed
// object handed on. The mark moves only when the counter passes it, and the
// counter is stored whether it did or not.
template <auto Counter, auto Peak, auto Object>
void CountAndCall() {
    const int value = *reinterpret_cast<int*>(Counter.Address()) + 1;
    *reinterpret_cast<int*>(Counter.Address()) = value;
    if (value > *reinterpret_cast<int*>(Peak.Address())) {
        *reinterpret_cast<int*>(Peak.Address()) = value;
    }
    reinterpret_cast<::nfs::memory::SlotPool*>(*reinterpret_cast<void**>(Object.Address()))->Allocate();
}

}  // namespace nfs::shape16

namespace {

NFS_BIND_CODE(0x00446b40, nfs::shape16::CountAndCall<
    NFS_COPY_LOCATION(data_0090D9F0), NFS_COPY_LOCATION(data_0090D9F4), ::nfs::anim::DirectoryPoolSlot<0>{}>);
NFS_DIAGNOSTIC_CODE(0x00446b40, nfs::shape16::CountAndCall<
    NFS_COPY_LOCATION(data_0090D9F0), NFS_COPY_LOCATION(data_0090D9F4), ::nfs::anim::DirectoryPoolSlot<0>{}>);
NFS_BIND_CODE(0x00446bb0, nfs::shape16::CountAndCall<
    NFS_COPY_LOCATION(data_0090D9F8), NFS_COPY_LOCATION(data_0090D9FC), ::nfs::anim::DirectoryPoolSlot<1>{}>);
NFS_DIAGNOSTIC_CODE(0x00446bb0, nfs::shape16::CountAndCall<
    NFS_COPY_LOCATION(data_0090D9F8), NFS_COPY_LOCATION(data_0090D9FC), ::nfs::anim::DirectoryPoolSlot<1>{}>);
NFS_BIND_CODE(0x00447d00, nfs::shape16::CountAndCall<
    NFS_COPY_LOCATION(data_0090DA8C), NFS_COPY_LOCATION(data_0090DA90), ::nfs::anim::DirectoryPoolSlot<3>{}>);
NFS_DIAGNOSTIC_CODE(0x00447d00, nfs::shape16::CountAndCall<
    NFS_COPY_LOCATION(data_0090DA8C), NFS_COPY_LOCATION(data_0090DA90), ::nfs::anim::DirectoryPoolSlot<3>{}>);
NFS_BIND_CODE(0x00448390, nfs::shape16::CountAndCall<
    NFS_COPY_LOCATION(data_0090DA94), NFS_COPY_LOCATION(data_0090DA98), ::nfs::anim::DirectoryPoolSlot<4>{}>);
NFS_DIAGNOSTIC_CODE(0x00448390, nfs::shape16::CountAndCall<
    NFS_COPY_LOCATION(data_0090DA94), NFS_COPY_LOCATION(data_0090DA98), ::nfs::anim::DirectoryPoolSlot<4>{}>);

}  // namespace
