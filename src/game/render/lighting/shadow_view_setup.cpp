#include "core/original_data/shared/view_state_publication_gate.h"
#include "game/math/scalar/fixed_point16_scale.h"
#include "game/render/lighting/shadow_view_setup.h"
#include "game/render/lighting/shadow_render_tuning.h"
#include "game/render/scene/view_projection.h"
#include "game/render/scene/scene_view.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {
namespace {

template <class T>
volatile T& At(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}
inline long double Wide(float value) { return value; }

}  // namespace

void ShadowViewSetup::Prepare(int index) {
    const unsigned shadowIndex = static_cast<unsigned>(index);
    static_assert(shadow_tuning::kViewAngles.size() ==
                  SceneViewRegistry::FirstCubeFace - SceneViewRegistry::FirstShadow);
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    if (shadowIndex >= shadow_tuning::kViewAngles.size()) return;
#endif
    const auto base = reinterpret_cast<unsigned>(SceneViewRegistry::Data());
    auto* const record = reinterpret_cast<SceneView*>(
        base + (SceneViewRegistry::FirstShadow + shadowIndex) *
                   sizeof(SceneView));
    void* const block = record->camera;
    if (Global<int>(NFS_AT(viewStatePublicationGate)) == 0) {
        const int whole = ::nfs::math::IntegerConversion::ToInt32(
            Wide(shadow_tuning::ViewAngle(shadowIndex)) * Global<const float>(::nfs::math::FixedPoint16ScaleAddress()));
        At<short>(block, 0xc4u) = static_cast<short>(whole / 360);
    }
    At<unsigned>(block, 0xbcu) = shadow_tuning::NearClipWord();
    At<unsigned>(block, 0xc0u) = shadow_tuning::FarClipWord();
    auto* const projection = static_cast<ViewProjectionPrefix*>(record->platform);
    ViewProjection::Configure(*projection, *record, {});
}

// 0x006D7950: cdecl, one index word, no returned value consumed.
void SetUpView_6d7950(int index) { ShadowViewSetup::Prepare(index); }

}  // namespace nfs::render

NFS_BIND_CODE(0x006d7950, nfs::render::SetUpView_6d7950);
NFS_DIAGNOSTIC_CODE(0x006d7950, nfs::render::SetUpView_6d7950);
