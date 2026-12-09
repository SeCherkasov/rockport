#include "core/field.h"
#include "game/memory/runtime_memory.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// NewTextureInfo, zEcstasy.obj.

namespace nfs::render {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00506170, 70 bytes. Allocate a 0x7C-byte texture info and a
// 0x20-byte platform block (0x00652AD0, cdecl, the operator new relay);
// the block's words +0x8..+0x1C are cleared when it came, and it (or
// null) is set into the info (0x006BED70, thiscall, `ret 0x4`). The info
// itself is not checked, as in the original. Answers the info. cdecl,
// bare `ret`.
using Set506170Fn = void NFS_THISCALL(void* self, void* value);

void* NewTextureInfo_506170() {
    void* const info = ::nfs::memory::runtime::Allocate(0x7cu);
    void* const plat = ::nfs::memory::runtime::Allocate(0x20u);
    if (plat != nullptr) {
        At<unsigned>(plat, 0x8) = 0u;
        At<unsigned>(plat, 0xc) = 0u;
        At<unsigned>(plat, 0x10) = 0u;
        At<unsigned>(plat, 0x14) = 0u;
        At<unsigned>(plat, 0x18) = 0u;
        At<unsigned>(plat, 0x1c) = 0u;
    }
    ::nfs::CodeAt<Set506170Fn>(0x006bed70u)(info, plat);
    return info;
}

}  // namespace nfs::render

NFS_BIND_CODE(0x00506170, nfs::render::NewTextureInfo_506170);
NFS_DIAGNOSTIC_CODE(0x00506170, nfs::render::NewTextureInfo_506170);
