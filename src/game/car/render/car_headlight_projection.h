#pragma once
#if defined(__x86_64__)
#include "game/car/render/car_headlight_projection_native.h"
#else
#pragma once

#include "core/original.h"

namespace nfs::render { struct SceneView; }

namespace nfs::car {

// A per-frame projected quad. The frame arena owns the copied matrix;
// the temporary quad is borrowed only during submission.
class CarHeadlightProjection final {
public:
    static void Render(render::SceneView* view, const void* pose);

private:
    struct Matrix;
    struct Quad;
    static Matrix* CopyPose(const void* pose);
    static bool FacesProjection(const Matrix& matrix);
    static void FillQuad(Quad& quad);
};

// Original 738180 packet: view, pose, ignored word; ECX is not an input.
void NFS_STDCALL RenderProjectedCarHeadlights(render::SceneView* view,
                                             const void* pose, unsigned);

}  // namespace nfs::car

#endif
