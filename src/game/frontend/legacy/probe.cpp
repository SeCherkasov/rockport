#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/garage/custom_hud_texture_packs.h"
#include "game/frontend/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
int Format(char* destination, const char* format, ...);
}  // namespace nfs::str



namespace nfs::frontend {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007B18A0, 71 bytes. Formats the name 0x008A15D4 with the index +0x1BC
// into a 0x40-byte buffer (bSPrintf 0x004647C0), hands it with the
// callback 0x007AA3B0 and this object to 0x00507DC0 (cdecl, four words)
// and stores whether that answered non-zero into the byte flag
// 0x009B9D50 + index, the index read again after the call. Thiscall, `ret`.
using Format7b18a0Fn = int(char* destination, const char* format, ...);
using Visit7b18a0Fn = int(const char* name, void* callback, void* context,
                          unsigned flags);

void NFS_THISCALL Probe_7b18a0(void* self) {
    char name[0x40];
    ::nfs::Named<Format7b18a0Fn>(&::nfs::str::Format)(
        name, reinterpret_cast<const char*>(NFS_AT(rdata_008A15D4)),
        At<unsigned>(self, 0x1bc));
    const int found = CodeAt<Visit7b18a0Fn>(0x00507dc0u)(
        name, CodeAddress<void*>(0x007aa3b0u), self, 0u);
    const unsigned index = At<unsigned>(self, 0x1bc);
    CustomHudTexturePacks::Instance().loaded[index] = found != 0;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007b18a0, nfs::frontend::Probe_7b18a0);
NFS_DIAGNOSTIC_CODE(0x007b18a0, nfs::frontend::Probe_7b18a0);
