#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "game/render/original_data/objects.h"

namespace nfs::shape {

// check the tag and clear two global words, cdecl
template <unsigned Magic, auto First, auto Second>
unsigned CheckMagicClear(const unsigned* tag) {
    if (*tag != Magic) {
        return 0u;
    }
    *reinterpret_cast<unsigned*>(First.Address()) = 0u;
    *reinterpret_cast<unsigned*>(Second.Address()) = 0u;
    return 1u;
}

}  // namespace nfs::shape

namespace {

NFS_BIND_CODE(0x004fd470,
    nfs::shape::CheckMagicClear<
        0x34202u, NFS_COPY_LOCATION(bss_0091604C), NFS_COPY_LOCATION(bss_00916050)>);
NFS_DIAGNOSTIC_CODE(0x004fd470,
    nfs::shape::CheckMagicClear<
        0x34202u, NFS_COPY_LOCATION(bss_0091604C), NFS_COPY_LOCATION(bss_00916050)>);

}  // namespace
