#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::memory {

void HeapFree(void* block);

}  // namespace nfs::memory

namespace nfs::shape15 {

// A global let go and cleared. Which function lets it go is the only thing that
// differs between the copies, and both of them are ours already, so both are
// reached by name.
template <auto Global, auto Target>
void ReleaseGlobal() {
    Target(*reinterpret_cast<void**>(Global.Address()));
    *reinterpret_cast<void**>(Global.Address()) = nullptr;
}

}  // namespace nfs::shape15

namespace {

NFS_BIND_CODE(0x0056aff0, nfs::shape15::ReleaseGlobal<NFS_COPY_LOCATION(bss_0091CF54), &::nfs::memory::HeapFree>);
NFS_DIAGNOSTIC_CODE(0x0056aff0, nfs::shape15::ReleaseGlobal<NFS_COPY_LOCATION(bss_0091CF54), &::nfs::memory::HeapFree>);

}  // namespace
