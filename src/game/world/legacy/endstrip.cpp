#include "core/field.h"
#include "game/render/shaders/shader_registry.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/render/geometry/immediate_strip.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep29 {
}  // namespace nfs::sweep29



// EndStrip, zSim.obj.

namespace nfs::world {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x006CF8B0, 0x006CF8F0, 0x006CF930 (exEndStrip) and 0x006CF970
// (eEndStrip), 55 bytes each, byte-for-byte copies (the first differs only
// in its call's rel32; nothing references it). Ends a strip: the word at
// 0x00982AD0 is stored through the pointer at 0x00982AC4, then the strip
// record is submitted (0x006E0770, cdecl, `add esp,0x1c`) with that
// pointer, 0, the word at 0x0093DEBC, the word at 0x00982ACC, 0x00986ED0,
// 0 and 0.
// Cdecl, bare `ret`, answers true (`mov al,0x1`).
using EndStrip6cf8f0Fn = void(void* owner, unsigned seed, unsigned view,
                              unsigned link, void* frame, void* sixth,
                              void* seventh);

static inline void EndStripBody_6cf8f0() {
    *Global<unsigned*>(NFS_AT(bss_00982AC4)) = NFS_OBJ(bss_00982AD0);
    ::nfs::CodeAt<EndStrip6cf8f0Fn>(0x006e0770u)(
        NFS_OBJ(bss_00982AC4, .field_00), 0, reinterpret_cast<unsigned>(::nfs::render::ShaderRegistry::Read(17)),
        Global<unsigned>(NFS_AT(bss_00982ACC)), ::nfs::render::ImmediateStrip::WorkingTransform(),
        nullptr, nullptr);
}

bool EndStrip_6cf8b0() {
    EndStripBody_6cf8f0();
    return true;
}

bool EndStrip_6cf8f0() {
    EndStripBody_6cf8f0();
    return true;
}

bool EndStrip_6cf930() {
    EndStripBody_6cf8f0();
    return true;
}

bool EndStrip_6cf970() {
    EndStripBody_6cf8f0();
    return true;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x006cf8b0, nfs::world::EndStrip_6cf8b0);
NFS_DIAGNOSTIC_CODE(0x006cf8b0, nfs::world::EndStrip_6cf8b0);
NFS_BIND_CODE(0x006cf8f0, nfs::world::EndStrip_6cf8f0);
NFS_DIAGNOSTIC_CODE(0x006cf8f0, nfs::world::EndStrip_6cf8f0);
NFS_BIND_CODE(0x006cf930, nfs::world::EndStrip_6cf930);
NFS_DIAGNOSTIC_CODE(0x006cf930, nfs::world::EndStrip_6cf930);
NFS_BIND_CODE(0x006cf970, nfs::world::EndStrip_6cf970);
NFS_DIAGNOSTIC_CODE(0x006cf970, nfs::world::EndStrip_6cf970);
