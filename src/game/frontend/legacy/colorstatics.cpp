#include "game/frontend/types/fe_color_channels.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Static initialisers of front-end colours (entries 89..109 of the
// initialiser table 0x008EA484). Each splits a packed ARGB word into four
// byte-wide words through 0x005B2D50 (FEColor, object in ecx, `ret 4`).
// The colours 0x0091CC14/28/38 are read by frontend/movie.cpp
// (0x00516630), the ones at 0x0091D484, 0x0091D8D8, 0x0091D8EC and
// 0x0091D914 by frontend/hud.cpp (0x00569FB0).

namespace nfs::frontend {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

void Split(unsigned object, unsigned value) {
    reinterpret_cast<FEColorChannels*>(object)->AssignPacked(value);
}

}  // namespace

// 0x008863F0, 16 bytes. 0x0091CC28 = 0xFFE6E6C8. Cdecl, bare `ret`.
void Initialise_8863f0() {
    Split(NFS_AT(bss_0091CC28), 0xffe6e6c8u);
}

// 0x00886400, 16 bytes. 0x0091CC14 = 0xFFFFAF41. Cdecl, bare `ret`.
void Initialise_886400() {
    Split(NFS_AT(bss_0091CC14), 0xffffaf41u);
}

// 0x00886410, 16 bytes. 0x0091CC38 = 0xFFAAE646. Cdecl, bare `ret`.
void Initialise_886410() {
    Split(NFS_AT(bss_0091CC38), 0xffaae646u);
}

// 0x00886580, 16 bytes. 0x0091D8D8 = 0xC8CFE9F2. Cdecl, bare `ret`.
void Initialise_886580() {
    Split(NFS_AT(bss_0091D8D8), 0xc8cfe9f2u);
}

// 0x00886590, 13 bytes. 0x0091D914 = 0xFFFFFFFF (`push 0xffffffff`).
// Cdecl, bare `ret`.
void Initialise_886590() {
    Split(NFS_AT(bss_0091D914), 0xffffffffu);
}

// 0x008865A0, 16 bytes. 0x0091D8EC = 0x50549AC0. Cdecl, bare `ret`.
void Initialise_8865a0() {
    Split(NFS_AT(bss_0091D8EC), 0x50549ac0u);
}

// 0x008865B0, 16 bytes. 0x0091D484 = 0xFF323232. Cdecl, bare `ret`.
void Initialise_8865b0() {
    Split(NFS_AT(bss_0091D484), 0xff323232u);
}

// 0x00886670, 11 bytes. Copies the word 0x0091CF90 into 0x0091D8FC as an
// integer move. Entry 109 of the same table as the HUD colours above;
// 0x0091D8FC has no other reader. Cdecl, bare `ret`.
void Initialise_886670() {
    NFS_OBJ(bss_0091D8FC) = Global<unsigned>(NFS_AT(bss_0091CF90));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x008863f0, nfs::frontend::Initialise_8863f0);
NFS_DIAGNOSTIC_CODE(0x008863f0, nfs::frontend::Initialise_8863f0);
NFS_BIND_CODE(0x00886400, nfs::frontend::Initialise_886400);
NFS_DIAGNOSTIC_CODE(0x00886400, nfs::frontend::Initialise_886400);
NFS_BIND_CODE(0x00886410, nfs::frontend::Initialise_886410);
NFS_DIAGNOSTIC_CODE(0x00886410, nfs::frontend::Initialise_886410);
NFS_BIND_CODE(0x00886580, nfs::frontend::Initialise_886580);
NFS_DIAGNOSTIC_CODE(0x00886580, nfs::frontend::Initialise_886580);
NFS_BIND_CODE(0x00886590, nfs::frontend::Initialise_886590);
NFS_DIAGNOSTIC_CODE(0x00886590, nfs::frontend::Initialise_886590);
NFS_BIND_CODE(0x008865a0, nfs::frontend::Initialise_8865a0);
NFS_DIAGNOSTIC_CODE(0x008865a0, nfs::frontend::Initialise_8865a0);
NFS_BIND_CODE(0x008865b0, nfs::frontend::Initialise_8865b0);
NFS_DIAGNOSTIC_CODE(0x008865b0, nfs::frontend::Initialise_8865b0);
NFS_BIND_CODE(0x00886670, nfs::frontend::Initialise_886670);
NFS_DIAGNOSTIC_CODE(0x00886670, nfs::frontend::Initialise_886670);
