#include "game/render/geometry/screen_grid_buffers.h"
#include "platform/render.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {
namespace {
constexpr unsigned VerticesPerSide = 10;
constexpr unsigned CellsPerSide = VerticesPerSide - 1;
constexpr unsigned VertexStride = 24;
constexpr unsigned IndexCount = CellsPerSide * CellsPerSide * 6;

template<class T> volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}
void* Device() { return Global<void*>(NFS_AT(bss_00982BDC)); }
}  // namespace

void ScreenGridBuffers::FillIndices(unsigned short* destination) {
    for (unsigned row = 0; row != CellsPerSide; ++row) {
        const unsigned base = row * VerticesPerSide;
        for (unsigned column = 0; column != CellsPerSide; ++column) {
            const unsigned corner = base + column;
            *destination++ = static_cast<unsigned short>(corner);
            *destination++ = static_cast<unsigned short>(corner + VerticesPerSide);
            *destination++ = static_cast<unsigned short>(corner + VerticesPerSide + 1);
            *destination++ = static_cast<unsigned short>(corner + VerticesPerSide + 1);
            *destination++ = static_cast<unsigned short>(corner + 1);
            *destination++ = static_cast<unsigned short>(corner);
        }
    }
}

long ScreenGridBuffers::Create() {
    using namespace ::nfs::platform::render;
    CreateBuffer(Device(), VerticesPerSide * VerticesPerSide * VertexStride, false, reinterpret_cast<void**>(NFS_AT(bss_00982C64)));
    // The vertex callback may replace the published device (0x006C2AC1).
    CreateBuffer(Device(), IndexCount * sizeof(unsigned short), false, reinterpret_cast<void**>(NFS_AT(bss_00982C68)));
    void* const indices = Global<void*>(NFS_AT(bss_00982C68));
    void* bits = nullptr;
    MapBuffer(indices, 0, 0, &bits, ::nfs::platform::render::MapAccess::Write);
    // Preserve the existing unchecked allocation/lock contract.
    FillIndices(static_cast<unsigned short*>(bits));
    return UnlockBuffer(Global<void*>(NFS_AT(bss_00982C68)));
}

// Native cdecl0/C3, final buffer Unlock result in EAX.
long CreateGridBuffers_6c2aa0() { return ScreenGridBuffers::Create(); }
}  // namespace nfs::render

NFS_BIND_CODE(0x006c2aa0, nfs::render::CreateGridBuffers_6c2aa0);
NFS_DIAGNOSTIC_CODE(0x006c2aa0, nfs::render::CreateGridBuffers_6c2aa0);
