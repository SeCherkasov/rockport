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
unsigned HashFormatted(const char* format, ...);
}  // namespace nfs::str



// LoadGauge, EA library unit 03.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

namespace {// 0x00573140 FEngHashString -- cdecl, variadic.
using Hash7a6ce0Fn = unsigned(const char* format, ...);
// 0x00508B10 -- cdecl, five stack words.
using LoadTextures7a6ce0Fn = void(unsigned* keys, int count,
                                  unsigned callback, void* context,
                                  int flag);
}  // namespace

// 0x007A6CE0, 149 bytes. Steps the gauge count +0x1BC and fills the
// five-key entry 0x009B9D60 + 0x14 * old count with the hashes of
// "TACH_FILL_%2.2d", "%0.4d_LINES_%2.2d" (+0x1C4 first),
// "TURBO_LINES_%2.2d", "TACH_NEEDLE_%2.2d" and "TURBO_NEEDLE_%2.2d" of the
// old count, then streams the five textures in (0x00508B10, callback
// 0x007A2D70 with this object). thiscall, bare `ret`.
void NFS_THISCALL LoadGauge_7a6ce0(void* self) {
    const int index = At<int>(self, 0x1bc);
    At<int>(self, 0x1bc) = index + 1;
    unsigned* const keys = CustomHudTexturePacks::Instance().textures[index];
    keys[0] = ::nfs::Named<Hash7a6ce0Fn>(&::nfs::str::HashFormatted)(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A1C48)), index);
    keys[1] = ::nfs::Named<Hash7a6ce0Fn>(&::nfs::str::HashFormatted)(
        reinterpret_cast<const char*>(NFS_AT(rdata_008B7368)), At<int>(self, 0x1c4),
        index);
    keys[2] = ::nfs::Named<Hash7a6ce0Fn>(&::nfs::str::HashFormatted)(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A1C34)), index);
    keys[3] = ::nfs::Named<Hash7a6ce0Fn>(&::nfs::str::HashFormatted)(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A1C20)), index);
    keys[4] = ::nfs::Named<Hash7a6ce0Fn>(&::nfs::str::HashFormatted)(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A1C0C)), index);
    ::nfs::CodeAt<LoadTextures7a6ce0Fn>(0x00508b10u)(keys, 5,
                                                     CodeAddress(0x007a2d70u),
                                                     self, 0);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a6ce0, nfs::frontend::LoadGauge_7a6ce0);
NFS_DIAGNOSTIC_CODE(0x007a6ce0, nfs::frontend::LoadGauge_7a6ce0);
