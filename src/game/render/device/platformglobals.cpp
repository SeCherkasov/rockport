#include "platform/resolutions.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Small accessors of the platform renderer's globals (zPlatform): the flag
// at 0x009017E4 the scene passes test (render/scenepass.cpp) stashed and
// put back, the current display mode out of the table at 0x009829FC
// indexed by 0x0090181C (render/resetdevice.cpp).

namespace nfs::render {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x006C13C0, 21 bytes. Keeps the flag at 0x009017E4 in 0x00982C44 and
// clears it. cdecl, no arguments, `ret`.
void StashPassFlag_6c13c0() {
    Global<int>(NFS_AT(bss_00982C44)) = Global<int>(NFS_AT(data_009017E4));
    Global<int>(NFS_AT(data_009017E4)) = 0;
}

// 0x006C13E0, 11 bytes. Puts the kept flag back into 0x009017E4. cdecl,
// no arguments, `ret`.
void RestorePassFlag_6c13e0() {
    Global<int>(NFS_AT(data_009017E4)) = Global<int>(NFS_AT(bss_00982C44));
}

// 0x006C2890, 21 bytes. Writes the word 0x009829FC[[0x0090181C]] (the
// current display mode) to *out. stdcall, one word, `ret 4`.
void NFS_STDCALL GetDisplayMode_6c2890(unsigned* out) {
    *out = ::nfs::platform::resolutions::CurrentRefresh();
}

// 0x006C2970, 21 bytes. The same bytes as 0x006C2890 under another
// address. stdcall, one word, `ret 4`.
void NFS_STDCALL GetDisplayMode_6c2970(unsigned* out) {
    *out = ::nfs::platform::resolutions::CurrentRefresh();
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006c13c0, nfs::render::StashPassFlag_6c13c0);
NFS_DIAGNOSTIC_CODE(0x006c13c0, nfs::render::StashPassFlag_6c13c0);
NFS_BIND_CODE(0x006c13e0, nfs::render::RestorePassFlag_6c13e0);
NFS_DIAGNOSTIC_CODE(0x006c13e0, nfs::render::RestorePassFlag_6c13e0);
NFS_BIND_CODE(0x006c2890, nfs::render::GetDisplayMode_6c2890);
NFS_DIAGNOSTIC_CODE(0x006c2890, nfs::render::GetDisplayMode_6c2890);
NFS_BIND_CODE(0x006c2970, nfs::render::GetDisplayMode_6c2970);
NFS_DIAGNOSTIC_CODE(0x006c2970, nfs::render::GetDisplayMode_6c2970);
