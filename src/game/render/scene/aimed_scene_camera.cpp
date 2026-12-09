#if defined(__x86_64__)
#include "game/render/scene/aimed_scene_camera.h"
#include "game/render/scene/aimed_scene_context.h"
#include "game/render/scene/scene_view.h"
#include "game/camera/views/camera_frame.h"
#include "game/camera/views/frame_publication.h"
#include "game/math/matrices/matrix.h"
#include "game/math/geometry/native_legacy_geometry.h"
#include "game/math/precision_arithmetic.h"
namespace nfs::render {
void AimedSceneCamera::Update(SceneView& view, int index, AimedSceneEnvironment& env,
                              AimedTargetScratch& scratch) {
    math::WithPrecision([&]<class Real>() {
        using math::Calculation;
        auto round = [](Calculation value) { return math::RoundCalculation<Real>(value); };
        auto store = [](Calculation value) { return math::StoreCalculation32(value); };
        float* aimed = scratch.aimed;
        float* faced = scratch.faced;
        if (env.flow == 3 && !env.cars.empty()) {
            const int wanted = view.index - 7;
            for (const auto& car : env.cars) {
                if (car.index != wanted || car.state != 0)
                    continue;
                const float first = car.facing[0], second = car.facing[1], third = car.facing[2];
                const float leadX = store(round(Calculation(first) * -.45f));
                aimed[0] = store(round(Calculation(leadX) + car.position[0]));
                aimed[1] = store(round(round(Calculation(second) * -.45f) + car.position[1]));
                const Calculation heldZ = round(round(Calculation(third) * -.45f) + car.position[2]);
                faced[0] = car.facing[0];
                faced[1] = car.facing[1];
                faced[2] = car.facing[2];
                const float trailZ = store(round(Calculation(car.up[2]) * .75f));
                aimed[0] = store(round(round(Calculation(car.up[0]) * .75f) + aimed[0]));
                aimed[1] = store(round(round(Calculation(car.up[1]) * .75f) + aimed[1]));
                aimed[2] = store(round(Calculation(trailZ) + heldZ));
            }
        } else if (env.flow == 6 && index < env.debug.Count()) {
            const float* start = env.debug.Probe(index);
            aimed[0] = start[0];
            aimed[1] = start[1];
            aimed[2] = start[2];
            const float* heading = env.debug.Probe(index);
            faced[0] = heading[0];
            faced[1] = heading[1];
            faced[2] = heading[2];
            const float* near = env.debug.Probe(index);
            const float nx = near[0], ny = near[1], nz = near[2];
            const float* far = env.debug.Probe(index);
            const float fx = far[0], fy = far[1], fz = far[2];
            const float leadZ = store(round(Calculation(nz) * 0));
            aimed[0] = store(round(round(Calculation(nx) * 0) + aimed[0]));
            aimed[1] = store(round(round(Calculation(ny) * 0) + aimed[1]));
            aimed[2] = store(round(Calculation(leadZ) + aimed[2]));
            const float trailX = store(round(Calculation(fx) * .75f));
            aimed[0] = store(round(Calculation(trailX) + aimed[0]));
            aimed[1] = store(round(round(Calculation(fy) * .75f) + aimed[1]));
            aimed[2] = store(round(round(Calculation(fz) * .75f) + aimed[2]));
        }
        faced[2] = store(round(Calculation(faced[2]) - .1f));
        const float up[3] = {0, 0, 1};
        math::NormaliseThreeBody(faced, faced);
        float eye[3];
        for (unsigned i = 0; i < 3; ++i)
            eye[i] = store(round(Calculation(faced[i]) + aimed[i]));
        float frame[16];
        math::BuildLookAtMatrix(frame, aimed, eye, up);
        auto* target = static_cast<camera::CameraFrame*>(view.camera);
        const volatile unsigned stepWord = 0;
        camera::PublishCameraFrame(*target, frame, stepWord, env.publication);
        if (env.publication.gate == 0)
            target->unknown2B0 = 0;
        if (env.publication.gate == 0)
            target->unknownB4 = 0;
        target->projectionBC = 1;
        target->projectionC0 = __builtin_bit_cast(float, static_cast<unsigned>(env.farPlaneWord));
        if (env.publication.gate == 0)
            target->projectionAngle = 0x65db;
    });
}
} // namespace nfs::render
#else
#include "core/original_data/shared/view_state_publication_gate.h"
#include "game/runtime/flow/manager.h"
#include "game/world/original_data/world_object_slots.h"
#include "game/race/session/session_race_settings.h"
#include "game/math/matrices/matrix.h"
#include "game/render/scene/aimed_scene_camera.h"
#include "game/render/scene/scene_view.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void NormaliseThree(float* result, const float* source);
}  // namespace nfs::math
namespace nfs::sweep03 {
void* NFS_THISCALL SentinelHeadOrNothing(void* self, void* key);
}  // namespace nfs::sweep03

namespace nfs::render {
struct __attribute__((may_alias)) AimedSceneCameraArguments {
    SceneView* volatile view;
    volatile int index;
};
static_assert(sizeof(AimedSceneCameraArguments) == 8);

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

// 0x00738840 -- cdecl, no arguments, bare `ret`.  Six instructions: answers
// whether the circular list at 0x009B27EC has anything in it, its head being
// the field itself when empty.
using AnyFn = bool();

// 0x00733C30 -- thiscall, one stack argument, `ret 4`.  Two instructions in
// the retail image, `xor eax,eax; ret 4`: a stub that always answers null.
using PickFn = void* NFS_THISCALL(void* self, int index);

// 0x00740420 -- thiscall, one stack argument, `ret 4`.  Answers the first node
// of the circular list when the argument is null, and null otherwise.
using WalkFn = void* NFS_THISCALL(void* list, void* limit);

// 0x004700D0 -- thiscall, two stack arguments, `ret 8`. The second stack word
// is a time step: 0x004700DA reads it with `fld`, not with `mov`. Declared int
// it worked by accident, the bits of 0 and 0.0f being the same, and the two
// other callers in the tree already say float.
using SubmitFn = void NFS_THISCALL(void* target, const float* frame,
                                   float step);

// One probe of the mode-six path: the picker stub, then the list walk over its
// answer.  Both results are dropped -- the three words the caller goes on to
// read are read from absolute 0, 4 and 8, which is what the retail image does
// in its stripped debug path.
const float* Probe(int index) {
    void* const picked = ::nfs::CodeAt<PickFn>(0x00733c30u)(
        &::nfs::race::SessionRaceSettings::Current(), index);
    static_cast<void>(::nfs::Named<WalkFn>(&::nfs::sweep03::SentinelHeadOrNothing)(
        NFS_OBJ(activeWorldInstance), picked));

    const float* origin = reinterpret_cast<const float*>(0);
    asm("" : "+r"(origin));
    return origin;
}

void SelectCarTarget(SceneView& view, float* aimed, float* faced) {
    const void* const sentinel = reinterpret_cast<void*>(NFS_AT(frontendRenderingCarRing));
    void* node = NFS_OBJ(frontendRenderingCarRing, .next);
    if (node != sentinel) {
        const int wanted = view.index - 7;
        do {
            if (At<int>(node, 0x31cu) == wanted &&
                At<int>(node, 0x57cu) == 0) {
                const float first = At<float>(node, 0x330u);
                const float second = At<float>(node, 0x334u);
                const float third = At<float>(node, 0x338u);

                // The first product is rounded through a stack slot, the
                // other two are not; that asymmetry is the original's and
                // is why these three lines do not read alike.
                const volatile float leadX = static_cast<float>(
                    static_cast<long double>(first) * -0.45f);
                aimed[0] = static_cast<float>(
                    static_cast<long double>(leadX) +
                    At<float>(node, 0x320u));
                aimed[1] = static_cast<float>(
                    static_cast<long double>(second) * -0.45f +
                    At<float>(node, 0x324u));
                const long double heldZ =
                    static_cast<long double>(third) * -0.45f +
                    At<float>(node, 0x328u);

                faced[0] = At<float>(node, 0x330u);
                faced[1] = At<float>(node, 0x334u);
                faced[2] = At<float>(node, 0x338u);

                // Here it is the third product that is rounded and the
                // first two that are not.
                const volatile float trailZ = static_cast<float>(
                    static_cast<long double>(At<float>(node, 0x358u)) *
                    0.75f);
                aimed[0] = static_cast<float>(
                    static_cast<long double>(At<float>(node, 0x350u)) *
                        0.75f +
                    aimed[0]);
                aimed[1] = static_cast<float>(
                    static_cast<long double>(At<float>(node, 0x354u)) *
                        0.75f +
                    aimed[1]);
                aimed[2] = static_cast<float>(
                    static_cast<long double>(trailZ) + heldZ);
            }
            node = At<void*>(node, 0u);
        } while (node != sentinel);
    }
}

// Mode 6 is the original stripped debug path. Its null probes are retained.
void SelectDebugTarget(const volatile int& argumentIndex, float* aimed, float* faced) {
    void* const owner = NFS_OBJ(activeWorldInstance);
    const int index = argumentIndex;
    if (index < At<int>(owner, 0xcu)) {
        const float* const start = Probe(index);
        aimed[0] = start[0];
        aimed[1] = start[1];
        aimed[2] = start[2];

        const float* const heading = Probe(index);
        faced[0] = heading[0];
        faced[1] = heading[1];
        faced[2] = heading[2];

        const float* const near = Probe(index);
        const float nearX = near[0];
        const float nearY = near[1];
        const float nearZ = near[2];

        const float* const far = Probe(index);
        const float farX = far[0];
        const float farY = far[1];
        const float farZ = far[2];

        // 0x00890968 is zero, so this whole triple contributes nothing but
        // the sign of a zero and the rounding of a NaN; it is written out
        // as the original wrote it.
        const float leadZ =
            static_cast<float>(static_cast<long double>(nearZ) * 0.0f);
        aimed[0] = static_cast<float>(
            static_cast<long double>(nearX) * 0.0f + aimed[0]);
        aimed[1] = static_cast<float>(
            static_cast<long double>(nearY) * 0.0f + aimed[1]);
        aimed[2] =
            static_cast<float>(static_cast<long double>(leadZ) + aimed[2]);

        const float trailX =
            static_cast<float>(static_cast<long double>(farX) * 0.75f);
        aimed[0] =
            static_cast<float>(static_cast<long double>(trailX) + aimed[0]);
        aimed[1] = static_cast<float>(
            static_cast<long double>(farY) * 0.75f + aimed[1]);
        aimed[2] = static_cast<float>(
            static_cast<long double>(farZ) * 0.75f + aimed[2]);
    }
}

void PublishTarget(void* target, float* aimed, float* faced) {
    faced[2] = static_cast<float>(static_cast<long double>(faced[2]) - 0.1f);

    alignas(16) float up[3] = {0.0f, 0.0f, 1.0f};
    math::NormaliseThree(faced, faced);

    alignas(16) float eye[3];
    eye[0] = static_cast<float>(static_cast<long double>(faced[0]) + aimed[0]);
    eye[1] = static_cast<float>(static_cast<long double>(faced[1]) + aimed[1]);
    eye[2] = static_cast<float>(static_cast<long double>(faced[2]) + aimed[2]);

    alignas(16) float frame[16];
    ::nfs::math::BuildLookAtMatrix(frame, aimed, eye, up);
    ::nfs::CodeAt<SubmitFn>(0x004700d0u)(target, frame, 0.0f);

    if (Global<int>(NFS_AT(viewStatePublicationGate)) == 0) {
        At<unsigned>(target, 0x2b0u) = 0;
    }
    if (Global<int>(NFS_AT(viewStatePublicationGate)) == 0) {
        At<unsigned>(target, 0xb4u) = 0;
    }
    At<unsigned>(target, 0xbcu) = 0x3f800000u;
    At<unsigned>(target, 0xc0u) = NFS_OBJ(data_008F9348);
    if (Global<int>(NFS_AT(viewStatePublicationGate)) == 0) {
        At<unsigned short>(target, 0xc4u) = 0x65dbu;
    }
}

}  // namespace

void AimedSceneCamera::UpdateArguments(AimedSceneCameraArguments& arguments) {
    SceneView& view = *arguments.view;
    void* const target = view.camera;
    alignas(16) float aim[3];
    alignas(16) float facing[3];
    // Native leaves these unwritten when no target matches. Keep its existing
    // indeterminate-input boundary until that gameplay contract is replaced.
    float* aimed = aim;
    float* faced = facing;
    asm("" : "+r"(aimed));
    asm("" : "+r"(faced));
    const unsigned modeAddress = NFS_AT(publishedGameFlow,
        __builtin_offsetof(::nfs::game::GameFlowManager, state));
    if (Global<int>(modeAddress) == 3 && CodeAt<AnyFn>(0x00738840u)()) {
        SelectCarTarget(view, aimed, faced);
    } else if (Global<int>(modeAddress) == 6) {
        SelectDebugTarget(arguments.index, aimed, faced);
    }
    PublishTarget(target, aimed, faced);
}

void AimedSceneCamera::Update(SceneView& view, int index) {
    AimedSceneCameraArguments arguments{&view, index};
    UpdateArguments(arguments);
}

struct AimedSceneCameraEntries {
    __attribute__((used, noinline)) static void Update(AimedSceneCameraArguments& arguments) {
        AimedSceneCamera::UpdateArguments(arguments);
    }
};
}  // namespace nfs::render

namespace nfs::math {
// Native 0x006D0B00: cdecl/two words. Index is captured only on mode 6.
__attribute__((naked, noinline)) void RefreshAimedFrame_6d0b00(
        [[maybe_unused]] void* record, [[maybe_unused]] int index) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&::nfs::render::AimedSceneCameraEntries::Update));
}
}  // namespace nfs::math

NFS_BIND_CODE(0x006d0b00, nfs::math::RefreshAimedFrame_6d0b00);
NFS_DIAGNOSTIC_CODE(0x006d0b00, nfs::math::RefreshAimedFrame_6d0b00);

#endif
