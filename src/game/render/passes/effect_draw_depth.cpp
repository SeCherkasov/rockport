#include "game/render/passes/effect_draw_numeric.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/math/vectors/vector_transform.h"
#include "game/render/scene/scene_view.h"
#include "game/render/passes/effect_draw_queue.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void TransformBoundsInPlace(const void* frame, void* lowest, void* highest);
}  // namespace nfs::math



// CentreDepth, zPlatform.obj.

namespace nfs::render {
namespace {

template <class T>
T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x006C6F30, 212 bytes. cdecl, bare `ret`. With a non-zero first argument
// the answer is zero and nothing else happens. Otherwise the box of six
// floats the second argument points at is copied -- low corner, high corner
// -- and carried through the frame of the third by 0x006BE800; its centre,
// each component `(high + low) * 0.5f` rounded to a float as it is stored,
// is carried through the matrix at +0x80 of the block the current frame
// record points at; and the answer is the float at +0xC0 of the block at the
// record's +0x40 less the result's third component, taken wide and
// truncated through the CRT.
//
// The record is the 0x70-byte entry of 0x009195E0 chosen by +0x04 of the
// object at 0x00982A20, read before the box is copied (0x006C6F45). The
// centre's fourth word is left as the frame had it: D3DXVec3Transform
// reads three.
int EffectDrawQueue::BoundsDepthKey(int skip, const float* box, const void* frame) {
    if (skip != 0) {
        return 0;
    }
    const unsigned index = At<unsigned>(NFS_OBJ(bss_00982A20), 0x4u);
    SceneView* const record = SceneViewRegistry::Get(index);

    return EffectBoundsDepth(box, frame, static_cast<unsigned char*>(record->platform) + 0x80,
                             At<float>(record->camera, 0xc0));
}

int CentreDepth_6c6f30(int skip, const float* box, const void* frame) {
    return EffectDrawQueue::BoundsDepthKey(skip, box, frame);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006c6f30, nfs::render::CentreDepth_6c6f30);
NFS_DIAGNOSTIC_CODE(0x006c6f30, nfs::render::CentreDepth_6c6f30);
