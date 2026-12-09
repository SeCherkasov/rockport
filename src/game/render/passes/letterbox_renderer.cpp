#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/render/passes/frontend_quad_renderer.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {
void* NFS_THISCALL Reset_6c0a30(void*);
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> T Read(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) + offset);
}
}
// 0x006D0970 (387 bytes, cdecl, no arguments).
//
// Draws the two cinematic letterbox bars.  The routine builds one scratch
// draw state on the stack (0x006C0A30 fills it with the defaults; the four
// dwords at +0x80..+0x8C are then forced to 0x80000000), fills in a quad of
// four xyz vertices and hands it to 0x006D1260 twice: once for the band
// [0 .. n] at the top of the 640x480 reference frame, once for the band
// [480-n .. 480] at the bottom, where n comes from the current bar height.
//
// The z of every vertex is zero and the fourth float of every vertex is left
// exactly as 0x006C0A30 wrote it -- the original never touches +0x0C, +0x1C,
// +0x2C or +0x3C in either call, and neither do we.
void FrontendQuadRenderer::DrawLetterbox() {
    void* const owner = NFS_OBJ(bss_00982B50);
    if (owner == nullptr) {
        return;
    }

    alignas(16) unsigned char state[0x94];
    nfs::render::Reset_6c0a30(state);
    At<unsigned>(state, 0x80u) = 0x80000000u;
    At<unsigned>(state, 0x84u) = 0x80000000u;
    At<unsigned>(state, 0x88u) = 0x80000000u;
    At<unsigned>(state, 0x8cu) = 0x80000000u;

    const float height = Read<float>(NFS_OBJ(bss_00919650, .field_40), 0xc8u);
    // fcomp against 0x00890968 then `test ah,0x41; jne exit': the original
    // leaves only when neither C0 nor C3 is set, that is only when the value
    // is strictly greater.  An unordered result exits, so the comparison is
    // spelled this way round and not as `if (height <= limit)'.
    if (!(height > NFS_OBJ(sharedFloatZero))) {
        return;
    }
    if (NFS_OBJ(bss_00919650, .field_08) == 0) {
        return;
    }
    if (Read<int>(NFS_OBJ(bss_00919650, .field_60), 0x10u) == 0) {
        return;
    }

    const int band = static_cast<int>(static_cast<long long>(
        height * NFS_OBJ(sharedFloat480)));
    const float upper = static_cast<float>(band);

    At<float>(state, 0x00u) = 0.0f;
    At<float>(state, 0x04u) = 0.0f;
    At<float>(state, 0x08u) = 0.0f;
    At<float>(state, 0x10u) = 640.0f;
    At<float>(state, 0x14u) = 0.0f;
    At<float>(state, 0x18u) = 0.0f;
    At<float>(state, 0x20u) = 640.0f;
    At<float>(state, 0x24u) = upper;
    At<float>(state, 0x28u) = 0.0f;
    At<float>(state, 0x30u) = 0.0f;
    At<float>(state, 0x34u) = upper;
    At<float>(state, 0x38u) = 0.0f;
    ::nfs::render::FrontendQuadRenderer::Render(state, owner, 0);

    const float lower = static_cast<float>(480 - band);

    At<float>(state, 0x00u) = 0.0f;
    At<float>(state, 0x04u) = lower;
    At<float>(state, 0x08u) = 0.0f;
    At<float>(state, 0x10u) = 640.0f;
    At<float>(state, 0x14u) = lower;
    At<float>(state, 0x18u) = 0.0f;
    At<float>(state, 0x20u) = 640.0f;
    At<float>(state, 0x24u) = 480.0f;
    At<float>(state, 0x28u) = 0.0f;
    At<float>(state, 0x30u) = 0.0f;
    At<float>(state, 0x34u) = 480.0f;
    At<float>(state, 0x38u) = 0.0f;
    ::nfs::render::FrontendQuadRenderer::Render(state, owner, 0);
}
}  // namespace nfs::render
namespace nfs::sweep29 {
void DrawLetterboxBars_6d0970() { render::FrontendQuadRenderer::DrawLetterbox(); }
}
NFS_BIND_CODE(0x006d0970, nfs::sweep29::DrawLetterboxBars_6d0970);
NFS_DIAGNOSTIC_CODE(0x006d0970, nfs::sweep29::DrawLetterboxBars_6d0970);
