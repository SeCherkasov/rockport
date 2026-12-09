#include "game/render/geometry/quad_buffers.h"
#include "platform/render.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::render {
}  // namespace nfs::render

// ClearByteThenBind, zSim.obj.

namespace nfs::render {
namespace {

// The quad-buffer draw at 0x006C1010 receives its state in ecx.
using Bound0Fn = void* NFS_THISCALL(void*);

void CloseIfOpen(QuadBufferState& state) {
    if (state.locked == 0) return;
    void* const buffer = state.vertices;
    if (buffer == nullptr) return;
    ::nfs::platform::render::UnlockBuffer(buffer);
    state.locked = 0;
}

}  // namespace

// 0x006D1F60. The member-and-global hybrid: a byte through the object in ecx
// is cleared first (0x006D1F60), and everything after that is the global form
// Stock loads ecx with 0x0093CAF4 at 0x006D1F82. The tail jump at
// 0x006D1F87 goes to the quad-buffer draw, 0x006C1010.
void* NFS_THISCALL ClearByteThenBind_6d1f60(void* self) {
    static_cast<::nfs::copy::Bss_009877CC*>(self)->field_00 = 0;
    auto& state = QuadBuffers::Global();
    CloseIfOpen(state);
    return ::nfs::CodeAt<Bound0Fn>(0x006c1010u)(
        &state);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006d1f60, nfs::render::ClearByteThenBind_6d1f60);
NFS_DIAGNOSTIC_CODE(0x006d1f60, nfs::render::ClearByteThenBind_6d1f60);
