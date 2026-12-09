#include "game/render/postprocess/surface_filter_kernels.h"
#include "core/hook.h"

// SubmitOne, zSim.obj.

namespace nfs::render {

// 0x006D40E0. Two arguments passed straight through with the selector 1 and
// the descriptor at 0x008F94F4. The answer of the callee is left in eax and
// the caller's next use of eax is not visible from here, so it is carried out.
unsigned SubmitOne_6d40e0(void* first, void* second) {
    return static_cast<unsigned>(::nfs::render::FullscreenPassRenderer::RenderTaps(
        first,
        second,
        1u,
        &SurfaceFilterKernels::Copy(),
        0u));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006d40e0, nfs::render::SubmitOne_6d40e0);
NFS_DIAGNOSTIC_CODE(0x006d40e0, nfs::render::SubmitOne_6d40e0);
