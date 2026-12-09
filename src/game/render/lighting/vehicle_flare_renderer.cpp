#if !defined(__x86_64__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/car/render/car_flare_renderer.h"
#include "game/render/geometry/frame_arena_storage.h"
#include "game/world/render/view_listener_registry.h"
#include "game/world/vehicles/carrenderinfo.h"
#include "game/render/lighting/vehicle_flare_renderer.h"
#include "game/render/scene/scene_view.h"
#include "game/runtime/frame.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/x87.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::math {
void CopyMatrix4x4_444fe0(void* destination, const void* source);
}

namespace nfs::render {

struct __attribute__((may_alias)) VehicleFlareRenderer::RenderArguments {
    SceneView* volatile view;
    int volatile quiet;
    int volatile stage;
};

struct VehicleFlareRenderer::VehiclePose {
    alignas(16) unsigned char basis[0x40];
    unsigned position[3];
};

namespace {
template <class T>
volatile T& Field(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(
        static_cast<unsigned char*>(base) + offset);
}
template <class T>
volatile T& Global(unsigned address) {
    return Field<T>(reinterpret_cast<void*>(address), 0);
}
void* Offset(void* base, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(base) + offset);
}
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return Field<Fn*>(Field<void*>(object, 0), offset);
}
long double Wide(float value) { return value; }

// These two history components pass through x87 in native 0x744F6E/74.
void CopyNumericFloat(void* destination, void* source) {
    asm volatile("flds %1\n\tfstps %0"
        : "=m"(Field<float>(destination, 0))
        : "m"(Field<float>(source, 0)) : "st", "memory");
}

float TrailLengthScale() {
    // The accepted NOS length fix scales deltas once per history segment.
    volatile float scalar = static_cast<float>(
        static_cast<long double>(::nfs::game::SimulationRefreshRate()) / 60.0f);
    return scalar;
}

using FillPose = void NFS_THISCALL(void* self, void* basis);
using AskViewer = bool NFS_THISCALL(void* self);
using QueryViewer = void* NFS_THISCALL(void* self);
void Draw(void* info, SceneView* view, const void* position,
          const void* basis, int flags, int quiet, int stage) {
    ::nfs::car::CarFlareRenderer::Render(
        *static_cast<::nfs::world::CarRenderInfo*>(info), *view,
        static_cast<const float*>(position), basis, flags, quiet, stage);
}

void* ReserveTrailPosition() {
    const unsigned block = Global<unsigned>(::nfs::render::FrameArenaCursorAddress());
    const unsigned after = block + 0x10u;
    const unsigned end = Global<unsigned>(::nfs::render::FrameArenaLimitAddress());
    if (after >= end) {
        const unsigned missed = Global<unsigned>(::nfs::render::FrameArenaOverflowBytesAddress()) + 0x10u;
        Global<unsigned>(::nfs::render::FrameArenaOverflowFlagAddress()) = 1u;
        Global<unsigned>(::nfs::render::FrameArenaOverflowBytesAddress()) = missed;
        return nullptr;
    }
    Global<unsigned>(::nfs::render::FrameArenaCursorAddress()) = after;
    return reinterpret_cast<void*>(block);
}
}  // namespace

void VehicleFlareRenderer::Render(SceneView& view, int quiet, int stage) {
    RenderArguments arguments{&view, quiet, stage};
    RenderBorrowed(arguments);
}

void VehicleFlareRenderer::RenderBorrowed(RenderArguments& arguments) {
    static_assert(sizeof(RenderArguments) == 12);
    const volatile auto& listeners = ::nfs::world::RenderViewListeners().descriptor;
    const int count = listeners.count;
    unsigned cursor = reinterpret_cast<unsigned>(listeners.data);
    if (cursor == cursor + static_cast<unsigned>(count) * 4u) return;
    for (;;) {
        RenderVehicle(arguments, Global<void*>(cursor));
        // Rendering callbacks may replace both the array and its count.
        const unsigned begin = reinterpret_cast<unsigned>(listeners.data);
        const int remaining = listeners.count;
        cursor += 4;
        if (cursor == begin + static_cast<unsigned>(remaining) * 4u) return;
    }
}

bool VehicleFlareRenderer::ViewerOwnsVehicle(SceneView& view, void* vehicle) {
    void* const head = Offset(&view, offsetof(SceneView, firstCameraMover));
    void* const link = view.firstCameraMover;
    if (link == head || link == nullptr) return false;
    void* const owner = Offset(link, 0xfffffffcu);
    if (owner == nullptr || Slot<AskViewer>(owner, 0x28)(owner)) return false;
    void* const seen = Slot<QueryViewer>(owner, 0x10)(owner);
    return seen != nullptr && Field<int>(seen, 0x94) == Field<int>(vehicle, 0x30);
}

void VehicleFlareRenderer::RenderVehicle(RenderArguments& arguments, void* vehicle) {
    if (Field<unsigned char>(vehicle, 0x60) != 0 ||
        Field<int>(vehicle, 0x28) != 3) return;
    void* const info = Field<void*>(vehicle, 0x44);
    if (info == nullptr) return;

    VehiclePose pose;
    Slot<FillPose>(vehicle, 0x18)(vehicle, pose.basis);
    pose.position[2] = Field<unsigned>(pose.basis, 0x38);
    pose.position[0] = Field<unsigned>(pose.basis, 0x30);
    pose.position[1] = Field<unsigned>(pose.basis, 0x34);
    // Native 0x744E88 performs this query after the pose callback.
    if (ViewerOwnsVehicle(*arguments.view, vehicle)) return;

    const int stage = arguments.stage;
    const int quiet = arguments.quiet;
    Draw(info, arguments.view, pose.position, pose.basis, 0, quiet, stage);
    void* const held = Field<void*>(vehicle, 0x44);
    if (quiet != 0) return;

    const int mode = arguments.view->index;
    if (mode == 1 || mode == 2) UpdateHistory(held, pose);

    void* const motion = Field<void*>(vehicle, 0x38);
    const float z = Field<float>(motion, 8);
    const float y = Field<float>(motion, 4);
    const float x = Field<float>(motion, 0);
    const long double speed = ::nfs::SquareRoot(
        (Wide(x) * x + Wide(y) * y) + Wide(z) * z);
    if (speed > Global<float>(NFS_AT(sharedFloat0p2)) &&
        Field<int>(info, 0x117c) != 0) RenderTrail(arguments, held);
}

void VehicleFlareRenderer::UpdateHistory(void* info, VehiclePose& pose) {
    if (Field<int>(info, 0x1280) < 0) Field<int>(info, 0x1280) = 0;
    const unsigned stepped = static_cast<unsigned>(Field<int>(info, 0x1280)) + 1u;
    Field<int>(info, 0x1280) = static_cast<int>(stepped);
    if (static_cast<int>(stepped) >= 3) Field<int>(info, 0x1280) = 0;
    const unsigned matrixSlot = static_cast<unsigned>(Field<int>(info, 0x1280));
    ::nfs::math::CopyMatrix4x4_444fe0(
        Offset(info, 0x1190 + matrixSlot * 0x40u), pose.basis);

    // The copy callback may change the slot; position uses the new value.
    const unsigned positionSlot = static_cast<unsigned>(Field<int>(info, 0x1280));
    void* const destination = Offset(info, 0x1250 + positionSlot * 0x10u);
    CopyNumericFloat(Offset(destination, 4), &pose.position[1]);
    CopyNumericFloat(Offset(destination, 8), &pose.position[2]);
    Field<unsigned>(destination, 0) = pose.position[0];
}

void VehicleFlareRenderer::RenderTrail(RenderArguments& arguments, void* info) {
    for (int left = 3; left > 0; --left) {
        const int ahead = static_cast<int>(static_cast<unsigned>(left) +
            static_cast<unsigned>(Field<int>(info, 0x1280)));
        const int here = static_cast<int>(static_cast<unsigned>(ahead) + 1u) % 3;
        const int next = static_cast<int>(static_cast<unsigned>(ahead) + 2u) % 3;
        void* const from = Offset(info, 0x1250 + static_cast<unsigned>(here) * 0x10u);
        void* const to = Offset(info, 0x1250 + static_cast<unsigned>(next) * 0x10u);
        RenderTrailSegment(arguments, info, here, from, to);
    }
}

void VehicleFlareRenderer::RenderTrailSegment(RenderArguments& arguments,
        void* info, int historySlot, void* from, void* to) {
    const int steps = Global<int>(NFS_AT(data_00903694));
    volatile float reach[3];
    for (unsigned axis = 0; axis < 3; ++axis) {
        reach[axis] = static_cast<float>(
            Wide(Field<float>(to, axis * 4u)) - Field<float>(from, axis * 4u));
    }
    if (steps <= 0) return;
    const float scalar = TrailLengthScale();
    for (unsigned axis = 0; axis < 3; ++axis) {
        reach[axis] = static_cast<float>(
            (Wide(Field<float>(to, axis * 4u)) - Field<float>(from, axis * 4u)) * scalar);
    }
    int step = 0;
    do {
        ++step;
        volatile float share = static_cast<float>(
            static_cast<long double>(step) / Global<int>(NFS_AT(data_00903694)));
        void* const block = ReserveTrailPosition();
        if (block == nullptr) continue;
        const float part = share;
        const long double first = Wide(reach[0]) * part;
        const long double second = Wide(reach[1]) * part;
        share = static_cast<float>(Wide(reach[2]) * part);
        const unsigned carried = Field<unsigned>(from, 8);
        const long double fromY = Wide(Field<float>(from, 4));
        Field<float>(block, 0) = static_cast<float>(first + Field<float>(from, 0));
        Field<float>(block, 4) = static_cast<float>(second + fromY);
        Field<float>(block, 8) = static_cast<float>(
            Wide(share) + __builtin_bit_cast(float, carried));
        Draw(info, arguments.view, block,
            Offset(info, 0x1190 + static_cast<unsigned>(historySlot) * 0x40u),
            8, 0, 2);
    } while (step < Global<int>(NFS_AT(data_00903694)));
}

struct VehicleFlareRendererEntries {
    __attribute__((used, noinline)) static void Render(void* arguments) {
        VehicleFlareRenderer::RenderBorrowed(
            *static_cast<VehicleFlareRenderer::RenderArguments*>(arguments));
    }
};

}  // namespace nfs::render

namespace nfs::world {
// Native 0x744E20 borrows three caller cells and returns without cleanup.
__attribute__((naked, noinline)) void VehicleRenderConn_RenderFlares(
        [[maybe_unused]] void* view, [[maybe_unused]] int quiet,
        [[maybe_unused]] int stage) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&::nfs::render::VehicleFlareRendererEntries::Render));
}
}  // namespace nfs::world

NFS_BIND_CODE(0x00744e20, nfs::world::VehicleRenderConn_RenderFlares);
NFS_DIAGNOSTIC_CODE(0x00744e20, nfs::world::VehicleRenderConn_RenderFlares);

// Native 0x750B00 is a bare jump to 0x744E20; share the physical entry.
NFS_BIND_CODE(0x00750b00, nfs::world::VehicleRenderConn_RenderFlares);

#endif
