#if defined(__x86_64__)
#include "game/render/scene/scene_view.h"
#include "game/render/scene/view_projection.h"
#include "game/math/native_transcendentals.h"
#include "game/math/calculation.h"
#include "game/math/scalar/integer_conversion.h"
#include <cstring>
namespace nfs::render {
alignas(16) constinit SceneView SceneViewRegistry::views_[SceneViewRegistry::Count]{};
namespace { template<class T> volatile T& Field(void* base,unsigned offset) {
 return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base)+offset);
}}
void SceneView::Initialize() {
 const auto viewIndex=this-SceneViewRegistry::Data();
 std::memset(this,0,sizeof *this);
 firstCameraMover=const_cast<void*>(static_cast<const volatile void*>(&firstCameraMover));
 lastCameraMover=firstCameraMover;
 index=static_cast<int>(viewIndex); unknown18=1; minimumPixelSize=4;
 platform=CameraPlatformState::ProjectionForView(static_cast<unsigned>(viewIndex));
}
int SceneView::ProjectedSphereSize(const float* centre, float radius) {
    return math::WithPrecision([&]<class Real>() -> int {
    void* const cameraFrame = camera;
    const Real dx = static_cast<Real>(centre[0]) -
                           Field<float>(cameraFrame, 0x40);
    const Real dy = static_cast<Real>(centre[1]) -
                           Field<float>(cameraFrame, 0x44);
    const Real dz = static_cast<Real>(centre[2]) -
                           Field<float>(cameraFrame, 0x48);
    const Real depth = dz * Field<float>(cameraFrame, 0x58) +
                              dy * Field<float>(cameraFrame, 0x54) +
                              dx * Field<float>(cameraFrame, 0x50);
    // Both comparisons deliberately let unordered values take the other path.
    if (-static_cast<Real>(radius) > depth) return 0;
    const Real distance =
        Real(::nfs::SquareRoot(dz * dz + dy * dy + dx * dx)) - Real(radius);
    const Real halfRadius = static_cast<Real>(radius) *
        Real(.5f);
    if (distance > halfRadius) {
        const Real scale = projectionScale;
        return math::IntegerConversion::ToInt32(scale / distance * radius);
    }
    const Real scale = projectionScale;
    return math::IntegerConversion::ToInt32(scale + scale);
    });
}

}

#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/render/scene/scene_view_layout.h"
#include "game/render/scene/scene_view.h"
#include "game/render/scene/view_projection.h"

#include "core/fill.h"
#include "core/hook.h"
#include "core/original_data/copy.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/frontend/original_data/objects.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {

// Interior labels are retained while callers move to the named registry.
alignas(16) constinit SceneView SceneViewRegistry::views_[SceneViewRegistry::Count]{};
static_assert(SceneViewRegistry::Count * sizeof(SceneView) == 0xa80);
NFS_COPY_ALIAS(bss_009195E8, render_scene_views, 8);
NFS_COPY_ALIAS(bss_00919620, render_scene_views, 64);
NFS_COPY_ALIAS(bss_00919640, render_scene_views, 96);
NFS_COPY_ALIAS(bss_00919648, render_scene_views, 104);
NFS_COPY_ALIAS(bss_00919650, render_scene_views, 112);
NFS_COPY_ALIAS(bss_009196C0, render_scene_views, 224);
NFS_COPY_ALIAS(bss_00919730, render_scene_views, 336);
NFS_COPY_ALIAS(bss_0091979C, render_scene_views, 444);
NFS_COPY_ALIAS(bss_009197A0, render_scene_views, 448);
NFS_COPY_ALIAS(bss_00919960, render_scene_views, 896);
NFS_COPY_ALIAS(bss_00919968, render_scene_views, 904);
NFS_COPY_ALIAS(bss_009199A0, render_scene_views, 960);
NFS_COPY_ALIAS(bss_009199C0, render_scene_views, 992);
NFS_COPY_ALIAS(bss_00919C70, render_scene_views, 1680);
NFS_COPY_ALIAS(bss_00919C78, render_scene_views, 1688);
NFS_COPY_ALIAS(bss_00919CB0, render_scene_views, 1744);
NFS_COPY_ALIAS(bss_00919CD0, render_scene_views, 1776);
NFS_COPY_ALIAS(bss_00919CD8, render_scene_views, 1784);
NFS_COPY_ALIAS(bss_00919DC8, render_scene_views, 2024);
NFS_COPY_ALIAS(bss_00919E00, render_scene_views, 2080);
NFS_COPY_ALIAS(bss_00919E20, render_scene_views, 2112);
NFS_COPY_ALIAS(bss_0091A058, render_scene_views, 2680);


namespace {

template<class T> volatile T& Field(void* storage, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(
        static_cast<unsigned char*>(storage) + offset);
}

// A node starts four bytes into its mover. A sentinel, null node, or node4
// has no owning mover. Arithmetic is explicitly the native 32-bit wrap.
bool HasCameraMover(unsigned node, unsigned sentinel) {
    return node != sentinel && node != 0 && node - 4u != 0;
}

// The decision consumes AL; the existing Detach entry also transports the
// complete physical EAX on the mode2 branch. Do not zero-extend the byte.
unsigned QueryMoverModeReply(void* mover) {
    void* const table = Field<void*>(mover, 0);
    void* const target = Field<void*>(table, 0x24);
    unsigned reply;
    asm volatile("call *%[target]"
                 : "=a"(reply), "+c"(mover)
                 : [target] "r"(target)
                 : "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
                   "st(4)", "st(5)", "st(6)", "st(7)");
    return reply;
}

void PublishCameraMode(unsigned mode) {
    *::nfs::OpaqueAt<volatile unsigned>(NFS_ADDR(RequestedCameraModeSlot())) = mode;
}

}  // namespace

void SceneView::Initialize() {
    void* const ring = reinterpret_cast<unsigned char*>(this) + 0x44;
    firstCameraMover = ring;
    lastCameraMover = ring;
    ::nfs::FillWords(this, 0u, 0x1cu);
    firstCameraMover = ring;
    lastCameraMover = ring;
    const int viewIndex = static_cast<int>(
        reinterpret_cast<unsigned>(this) - reinterpret_cast<unsigned>(SceneViewRegistry::Data())) / 0x70;
    // The constructor writes the float's word without an x87 operation.
    Field<unsigned>(this, 0x18) = 0x3f800000u;
    index = viewIndex;
    platform = CameraPlatformState::ProjectionForView(static_cast<unsigned>(viewIndex));
    unknown64 = nullptr;
    unknown68 = nullptr;
    unknown6c = nullptr;
    minimumPixelSize = 4;
}

int SceneView::ProjectedSphereSize(const float* centre, float radius) {
    void* const cameraFrame = camera;
    const long double dx = static_cast<long double>(centre[0]) -
                           Field<float>(cameraFrame, 0x40);
    const long double dy = static_cast<long double>(centre[1]) -
                           Field<float>(cameraFrame, 0x44);
    const long double dz = static_cast<long double>(centre[2]) -
                           Field<float>(cameraFrame, 0x48);
    const long double depth = dz * Field<float>(cameraFrame, 0x58) +
                              dy * Field<float>(cameraFrame, 0x54) +
                              dx * Field<float>(cameraFrame, 0x50);
    // Both comparisons deliberately let unordered values take the other path.
    if (-static_cast<long double>(radius) > depth) return 0;
    const long double distance =
        ::nfs::SquareRoot(dz * dz + dy * dy + dx * dx) - radius;
    const long double halfRadius = static_cast<long double>(radius) *
        Field<float>(reinterpret_cast<void*>(NFS_AT(sharedGeneralHalf)), 0);
    if (distance > halfRadius) {
        const long double scale = projectionScale;
        return math::IntegerConversion::ToInt32(scale / distance * radius);
    }
    const long double scale = projectionScale;
    return math::IntegerConversion::ToInt32(scale + scale);
}

void SceneView::AttachCameraMover(void* mover) {
    void* const node = ::nfs::Opaque<void*>(
        mover != nullptr ? static_cast<unsigned char*>(mover) + 4 : nullptr);
    void* const ring = reinterpret_cast<unsigned char*>(this) + 0x44;
    void* const oldFirst = firstCameraMover;
    // Keep these stores separate: the old first node may be the ring itself.
    firstCameraMover = node;
    Field<void*>(oldFirst, 4) = node;
    Field<void*>(node, 4) = ring;
    Field<void*>(node, 0) = oldFirst;
    (void)UpdateCameraMode();
}

unsigned SceneView::DetachCameraMover(void* mover) {
    void* const node = ::nfs::Opaque<void*>(
        mover != nullptr ? static_cast<unsigned char*>(mover) + 4 : nullptr);
    void* const forward = Field<void*>(node, 0);
    void* const back = Field<void*>(node, 4);
    Field<void*>(back, 0) = forward;
    Field<void*>(forward, 4) = back;
    return UpdateCameraMode();
}

unsigned SceneView::UpdateCameraMode() {
    SceneView& primary = SceneViewRegistry::Primary();
    const unsigned sentinel = reinterpret_cast<unsigned>(&primary.firstCameraMover);
    unsigned primaryHead = reinterpret_cast<unsigned>(primary.firstCameraMover);

    if (HasCameraMover(primaryHead, sentinel)) {
        SceneView& secondary = SceneViewRegistry::Secondary();
        const unsigned secondaryHead = reinterpret_cast<unsigned>(secondary.firstCameraMover);
        const unsigned secondarySentinel =
            reinterpret_cast<unsigned>(&secondary.firstCameraMover);
        if (HasCameraMover(secondaryHead, secondarySentinel)) {
            PublishCameraMode(3);
            return primaryHead;
        }

        SceneView& watcher = SceneViewRegistry::Rear();
        const unsigned watcherHead = reinterpret_cast<unsigned>(watcher.firstCameraMover);
        const unsigned watcherSentinel =
            reinterpret_cast<unsigned>(&watcher.firstCameraMover);
        if (HasCameraMover(watcherHead, watcherSentinel)) {
            const unsigned reply = QueryMoverModeReply(
                reinterpret_cast<void*>(primaryHead - 4u));
            if (static_cast<unsigned char>(reply) == 0) {
                PublishCameraMode(2);
                return reply;
            }
            // Only this callback path reloads the primary head. The mover
            // may have detached itself; the other paths retain the snapshot.
            primaryHead = reinterpret_cast<unsigned>(primary.firstCameraMover);
        }
    }

    if (primaryHead == sentinel || primaryHead == 0) {
        PublishCameraMode(0);
        return primaryHead;
    }
    const unsigned mover = primaryHead - 4u;
    PublishCameraMode(1);
    // Native writes1 before testing the wrapped owner, including node4.
    if (mover == 0) PublishCameraMode(0);
    return mover;
}

}  // namespace nfs::render

NFS_BIND_CODE(0x00405f80, nfs::render::SceneViewRegistry::Get);
NFS_DIAGNOSTIC_CODE(0x00405f80, nfs::render::SceneViewRegistry::Get);

NFS_BIND_CODE(0x006cfa10, nfs::render::SceneView::UpdateCameraMode);
NFS_DIAGNOSTIC_CODE(0x006cfa10, nfs::render::SceneView::UpdateCameraMode);

#endif
