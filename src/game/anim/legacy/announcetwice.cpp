#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "core/original_data/location.h"
#include "game/anim/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
}  // namespace nfs::memory



namespace nfs::shape5 {

// A global built on first use, with a byte beside it saying whether that has
// happened. Nothing here is guarded against a second thread; neither is the
// original.
template <auto Flag, auto Slot, auto Text, unsigned Count,
          unsigned Size>
void CreateOnce() {
    if (*reinterpret_cast<unsigned char*>(Flag.Address()) != 0) {
        return;
    }
    *reinterpret_cast<void**>(Slot.Address()) =
        ::nfs::CodeAt<void*(unsigned, unsigned, unsigned, unsigned)>(0x004662e0u)(
            Size, Count, Text.Address(), 0u);
    *reinterpret_cast<unsigned char*>(Flag.Address()) = 1;
}

}  // namespace nfs::shape5

namespace {

NFS_BIND_CODE(0x00447640, nfs::shape5::CreateOnce<NFS_COPY_LOCATION(data_0090DA6C), NFS_COPY_LOCATION(data_0090DA68), NFS_COPY_LOCATION(rdata_008935A8), 0x8u, 0x14u>);
NFS_DIAGNOSTIC_CODE(0x00447640, nfs::shape5::CreateOnce<NFS_COPY_LOCATION(data_0090DA6C), NFS_COPY_LOCATION(data_0090DA68), NFS_COPY_LOCATION(rdata_008935A8), 0x8u, 0x14u>);

}  // namespace
