#include "core/hook.h"
#include "core/original.h"
#include "game/init/loader_storage.h"

// Static initialisers of two protected values, each the answer of a
// protected operation of protect/ops.cpp applied to (0, 0).

namespace nfs::protect {
namespace {

// 0x006662B0 / 0x00666320 -- ApplyHooked, cdecl, two words, answer in eax.
using Apply886d70Fn = unsigned(unsigned first, unsigned second);

}  // namespace

// 0x00886D70, 18 bytes. 0x008F8338 = 0x006662B0(0, 0). Cdecl, bare `ret`.
void Initialise_886d70() {
    ::nfs::init::CurrentRegionLoader().field_4 =
        ::nfs::CodeAt<Apply886d70Fn>(0x006662b0u)(0u, 0u);
}

// 0x00886D90, 18 bytes. 0x008F8350 = 0x00666320(0, 0). Cdecl, bare `ret`.
void Initialise_886d90() {
    ::nfs::init::CurrentTrackLoader().operation =
        ::nfs::CodeAt<Apply886d70Fn>(0x00666320u)(0u, 0u);
}

}  // namespace nfs::protect

NFS_BIND_CODE(0x00886d70, nfs::protect::Initialise_886d70);
NFS_DIAGNOSTIC_CODE(0x00886d70, nfs::protect::Initialise_886d70);
NFS_BIND_CODE(0x00886d90, nfs::protect::Initialise_886d90);
NFS_DIAGNOSTIC_CODE(0x00886d90, nfs::protect::Initialise_886d90);
