#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
namespace {
template<class T> T& At(void* object, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(object) + offset);
}
}  // namespace
}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {

using LoadFn_5504d0 = int(const void* name, unsigned first, unsigned second,
                          unsigned third);

}  // namespace

// 0x00552C30, 26 bytes. Same as 0x005504D0 with byte +0x09, package
// 0x0089C3E4 and callback 0x00551040. Thiscall, no stack words, `ret`.
int NFS_THISCALL Load_552c30(void* self) {
    At<unsigned char>(self, 0x9u) = 1;
    return ::nfs::CodeAt<LoadFn_5504d0>(0x00507dc0u)(
        reinterpret_cast<const void*>(NFS_AT(rdata_0089C3E4)), CodeAddress(0x00551040u),
        reinterpret_cast<unsigned>(self), 0u);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00552c30, nfs::frontend::Load_552c30);
NFS_DIAGNOSTIC_CODE(0x00552c30, nfs::frontend::Load_552c30);
