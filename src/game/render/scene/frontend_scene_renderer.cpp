#include "game/world/original_data/world_object_slots.h"
#include "game/render/scene/scene_view_layout.h"
#include "game/render/scene/frontend_scene_renderer.h"
#include "game/car/render/car_view_renderer.h"
#include "game/frontend/manager/manager.h"

#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>

namespace nfs::math {
void CopyMatrix4x4_444fe0(void* destination, const void* source);
}

namespace nfs::render {
namespace {

template<class T> volatile T& Field(void* storage, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(
        static_cast<unsigned char*>(storage) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}

float Narrow(long double value) {
    volatile float rounded = static_cast<float>(value);
    return rounded;
}

void OffsetReflectedCar(float* point, float* transform, void* car) {
    void* const placement = Field<void*>(car, 0x17b4);
    const long double alongX = static_cast<long double>(point[0]) +
        Global<float>(NFS_AT(data_009053C0));
    const long double alongY = static_cast<long double>(point[1]) +
        Global<float>(NFS_AT(data_009053C4));
    // Native 750A5A rounds z before the row products, while x/y stay extended.
    Field<float>(point, 8) = static_cast<float>(
        static_cast<long double>(Global<float>(NFS_AT(data_009053C8))) + point[2]);
    for (unsigned component = 8; component != 11; ++component)
        Field<float>(transform, component * 4) =
            -static_cast<long double>(Field<float>(transform, component * 4));
    const long double reach = Field<float>(placement, 0xf4);
    const long double firstTerm = static_cast<long double>(transform[8]) * reach;
    const float secondTerm = Narrow(reach * transform[9]);
    const float thirdTerm = Narrow(reach * transform[10]);
    Field<float>(point, 0) = static_cast<float>(alongX + firstTerm);
    Field<float>(point, 4) = static_cast<float>(alongY + secondTerm);
    Field<float>(point, 8) = static_cast<float>(
        static_cast<long double>(point[2]) + thirdTerm);
}

struct __attribute__((may_alias)) FrontendRenderArguments {
    SceneView* volatile view;
    void* volatile reflectionContext;
};
static_assert(sizeof(FrontendRenderArguments) == 8);
static_assert(offsetof(FrontendRenderArguments, reflectionContext) == 4);

}  // namespace

void FrontendSceneRenderer::RenderArguments(SceneView* const volatile& view,
                                            void* const volatile& reflectionContext) {
    if (Global<void*>(NFS_AT(data_00903320)) == nullptr) return;
    if (reflectionContext != nullptr) {
        const auto* const current = ::nfs::frontend::FEManager::Current();
        if (current->GarageType() == 5) return;
    }
    (void)::nfs::render::SceneViewLayout::RequestedCameraMode();
    void* const ring = reinterpret_cast<void*>(NFS_AT(frontendRenderingCarRing));
    void* entry = Field<void*>(ring, 0);
    for (; entry != ring; entry = Field<void*>(entry, 0)) {
        void* const car = Field<void*>(entry, 0x318);
        if (car == nullptr || Field<int>(entry, 0x574) == 0) continue;
        const int tail = Field<int>(car, 0x1628);
        alignas(16) float transform[16];
        math::CopyMatrix4x4_444fe0(transform,
            static_cast<unsigned char*>(entry) + 0x330);
        float point[4];
        const unsigned x = Field<unsigned>(entry, 0x320);
        const unsigned z = Field<unsigned>(entry, 0x328);
        const unsigned y = Field<unsigned>(entry, 0x324);
        StoreWord<unsigned>(point, 0, x);
        // Native holds this cell through the offset work and the car call.
        void* const reflection = reflectionContext;
        StoreWord<unsigned>(point, 8, z);
        StoreWord<unsigned>(point, 4, y);
        const unsigned mode = reflection != nullptr ? 1u : 0u;
        if (reflection != nullptr) OffsetReflectedCar(point, transform, car);
        void* const tires = static_cast<unsigned char*>(entry) + 0x370;
        void* const brakes = static_cast<unsigned char*>(entry) + 0x470;
        SceneView* const currentView = view;
        // 74E160 takes twelve cells and ret 0x30. Three pointer/float cells
        // have integer types in its accepted interface; preserve their bits.
        (void)::nfs::car::RenderCarView(reinterpret_cast<::nfs::car::CarRenderInfoConstruction*>(car), currentView, point, transform, tires,
            brakes, reinterpret_cast<int>(tires), mode, 0,
            reinterpret_cast<int>(reflection), 0x3f800000u, tail, tail);
    }
}

void FrontendSceneRenderer::RenderCars(SceneView* view, void* reflectionContext) {
    RenderArguments(view, reflectionContext);
}

struct FrontendSceneRendererEntries {
    __attribute__((used, noinline)) static void Render(FrontendRenderArguments& arguments) {
        FrontendSceneRenderer::RenderArguments(arguments.view, arguments.reflectionContext);
    }
};

// Preserve both caller cells across the matrix-copy and car callbacks.
__attribute__((naked, noinline)) void RenderFrontEndCars(
        [[maybe_unused]] SceneView* view, [[maybe_unused]] void* reflectionContext) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&FrontendSceneRendererEntries::Render));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x00750980, nfs::render::RenderFrontEndCars);
NFS_DIAGNOSTIC_CODE(0x00750980, nfs::render::RenderFrontEndCars);
