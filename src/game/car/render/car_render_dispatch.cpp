#include "game/render/particles/xbox360_particles.h"
#include "game/render/scene/scene_view_layout.h"
#include "game/render/scene/render_frame_stamp.h"
#include "game/car/render/car_render_conn.h"
#include "game/sim/packet_dispatch.h"
#include "game/car/render/car_view_renderer.h"
#include "game/car/render/car_service_packet.h"
#include "game/render/scene/scene_view.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::math {
void CopyMatrix4x4_444fe0(void*, const void*);
float* NFS_THISCALL Copy4Into(float*, const float*);
void* eMulVector(void*, const void*, const void*);
long double NFS_THISCALL DistanceToStoredPoint(void*, const float*);
}
namespace nfs::sweep19 {
bool NFS_THISCALL FirstEntryMatches_744bb0(void*, void*);
int NFS_THISCALL EitherGlobalMatches_744c00(void*);
}
namespace nfs::sim { unsigned NFS_THISCALL Sim_Connection_Service(void*, unsigned); }
namespace nfs::car {
using DispatchWord = unsigned __attribute__((may_alias));
struct __attribute__((may_alias)) CarRenderArguments {
    render::SceneView* volatile view;
    volatile unsigned mirrored;
};
static_assert(sizeof(CarRenderArguments) == 8);

// Borrowed dispatch-facing storage; the frame owner and all providers keep
// their existing object and allocation. No duplicate resource ownership.
struct __attribute__((may_alias)) CarDispatchState {
    unsigned char unk_00[0x28];
    volatile int lifecycle;
    unsigned char unk_2c[4];
    volatile unsigned ownerId;
    const float* volatile relativeMatrix;
    unsigned char unk_38[0xc];
    void* volatile renderer;
    unsigned char unk_48[8];
    float anchor[4];
    volatile unsigned char framePending;
    unsigned char unk_61[0xcf];
    unsigned char tireMatrices[0x100];
    unsigned char brakeMatrices[0x100];
    float matrix[16];
    unsigned char unk_370[0x58];
    volatile unsigned frameStamp;
    volatile unsigned drawnStamp;
    volatile float nearestDistance;
    unsigned char unk_3d4[0x24];
    volatile unsigned flags;
};
static_assert(offsetof(CarDispatchState, ownerId) == 0x30);
static_assert(offsetof(CarDispatchState, relativeMatrix) == 0x34);
static_assert(offsetof(CarDispatchState, renderer) == 0x44);
static_assert(offsetof(CarDispatchState, anchor) == 0x50);
static_assert(offsetof(CarDispatchState, framePending) == 0x60);
static_assert(offsetof(CarDispatchState, tireMatrices) == 0x130);
static_assert(offsetof(CarDispatchState, brakeMatrices) == 0x230);
static_assert(offsetof(CarDispatchState, matrix) == 0x330);
static_assert(offsetof(CarDispatchState, frameStamp) == 0x3c8);
static_assert(offsetof(CarDispatchState, drawnStamp) == 0x3cc);
static_assert(offsetof(CarDispatchState, nearestDistance) == 0x3d0);
static_assert(offsetof(CarDispatchState, flags) == 0x3f8);
static_assert(sizeof(CarDispatchState) == sizeof(CarRenderConn));

namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
unsigned Bits(const volatile float& value) {
    return *reinterpret_cast<const volatile DispatchWord*>(&value);
}
void StoreRaw(float& destination, unsigned word) {
    *reinterpret_cast<volatile DispatchWord*>(&destination) = word;
}
struct __attribute__((may_alias)) MoverOwner {
    unsigned char unk_00[0x94];
    volatile unsigned id;
    unsigned char unk_98[0x30];
    volatile unsigned short relativePose;
};
static_assert(offsetof(MoverOwner, relativePose) == 0xc8);
struct Mover;
using OwnerEntry = MoverOwner* NFS_THISCALL(Mover*);
using TestEntry = bool NFS_THISCALL(Mover*);
struct __attribute__((may_alias)) MoverTable {
    unsigned unk_00[4];
    OwnerEntry* owner;
    unsigned unk_14[4];
    TestEntry* playerHidden;
    TestEntry* viewHidden;
};
static_assert(offsetof(MoverTable, owner) == 0x10);
static_assert(offsetof(MoverTable, playerHidden) == 0x24);
static_assert(offsetof(MoverTable, viewHidden) == 0x28);
struct __attribute__((may_alias)) Mover { MoverTable* volatile table; };
struct FirstMover { Mover* entry; bool linked; };
class MoverRing {
public:
    explicit MoverRing(render::SceneView* view) : head_(&view->firstCameraMover) {}
    FirstMover First() const {
        void* head = *head_;
        if (!head || reinterpret_cast<unsigned>(head) ==
                         reinterpret_cast<unsigned>(head_)) return {nullptr, false};
        return {reinterpret_cast<Mover*>(reinterpret_cast<unsigned>(head) - 4u), true};
    }
private:
    void* volatile* head_;
};
MoverOwner* Owner(Mover* mover) { return mover->table->owner(mover); }
bool OwnedBy(MoverOwner* owner, CarDispatchState& connection) {
    return owner && owner->id == connection.ownerId;
}
struct __attribute__((may_alias)) RendererState {
    unsigned char unk_00[0x1628];
    volatile unsigned lod;
};
// Native 751093..7510B2 performs F32 loads/FCHS/F32 stores, while depth
// remains wide. These three scalar flips retain that numerical boundary.
void FlipAxis(float& value) {
    asm volatile("flds %0; fchs; fstps %0" : "+m"(value) : : "st");
}
}  // namespace

struct RenderDispatchFrame {
    CarRenderConn* owner;
    CarDispatchState* state;
    render::SceneView* heldView;
    MoverRing ring;
    Mover* first;
    void* renderer;
    alignas(16) float matrix[16];
    float position[4];
    unsigned flags;
    unsigned poseMirrored;
    RenderDispatchFrame(CarRenderConn* connection, CarDispatchState* storage,
                        render::SceneView* view)
        : owner(connection), state(storage), heldView(view), ring(view),
          first(nullptr), renderer(nullptr), flags(0), poseMirrored(0) {}
};

unsigned CarRenderConn::BeginRenderFrame() {
    auto& state = *reinterpret_cast<CarDispatchState*>(this);
    if (state.frameStamp != ::nfs::render::ReadRenderFrameStampVolatile())
        *reinterpret_cast<volatile DispatchWord*>(&state.nearestDistance) = 0x497423f0u;
    return ::nfs::render::ReadRenderFrameStampVolatile();
}

bool CarRenderConn::AcceptRenderView(RenderDispatchFrame& frame,
                                    volatile CarRenderArguments& incoming) {
    auto& state = *frame.state;
    frame.first = frame.ring.First().entry;
    if (frame.first && !frame.first->table->viewHidden(frame.first) &&
        OwnedBy(Owner(frame.first), state)) return false;

    const int kind = frame.heldView->index;
    if (kind == 4 || kind == 5) {
        auto* const player = kind == 4 ? &render::SceneViewRegistry::Primary()
                                      : &render::SceneViewRegistry::Secondary();
        FirstMover first = MoverRing(player).First();
        if (first.linked) {
            if (first.entry && !first.entry->table->playerHidden(first.entry) &&
                OwnedBy(Owner(first.entry), state)) return false;
            // Native 750F09 reloads the original view only on this branch.
            frame.heldView = incoming.view;
        }
    }
    const int type = frame.heldView->index;
    if (type >= 0x12 && type <= 0x17) {
        Mover* first = MoverRing(&render::SceneViewRegistry::Primary()).First().entry;
        if (first && OwnedBy(Owner(first), state)) return false;
    }
    // Supplied Xenon OnRender cave at 750F48: primary game views only.
    if (frame.first && (frame.heldView->index == 1 || frame.heldView->index == 2) &&
        !frame.first->table->playerHidden(frame.first))
        render::xbox360_particles::QueueCar(this);
    if (frame.heldView->index == 3) {
        // Native invokes the saved first entry even if this list was empty.
        MoverOwner* owner = Owner(frame.first);
        Global<MoverOwner* volatile>(NFS_AT(bss_009B078C)) = owner;
        if (OwnedBy(owner, state)) return false;
    }
    if (frame.first) {
        const int now = frame.heldView->index;
        if (now == 1 || now == 2 || now == 3) {
            const long double distance = math::DistanceToStoredPoint(frame.first,
                &state.matrix[12]);
            const float nearest = state.nearestDistance;
            state.nearestDistance = nearest < distance ? nearest : static_cast<float>(distance);
        }
    }
    frame.renderer = state.renderer;
    return frame.renderer != nullptr;
}

bool CarRenderConn::PrepareRenderPose(RenderDispatchFrame& frame,
                                     volatile CarRenderArguments& incoming) {
    const int mode = static_cast<int>(::nfs::render::SceneViewLayout::RequestedCameraMode());
    if (incoming.mirrored && (incoming.view->index != 4 || mode >= 3)) return false;
    auto& state = *frame.state;
    math::CopyMatrix4x4_444fe0(frame.matrix, state.matrix);
    render::SceneView* matchView = incoming.view;
    long double depth;
    if (sweep19::FirstEntryMatches_744bb0(this, matchView)) {
        MoverOwner* owner = Owner(frame.ring.First().entry);
        if (owner->relativePose == 1) {
            math::CopyMatrix4x4_444fe0(frame.matrix, state.relativeMatrix);
            float anchor[4];
            math::Copy4Into(anchor, state.anchor);
            math::eMulVector(frame.position, frame.matrix, anchor);
            frame.matrix[12] = static_cast<float>(
                static_cast<long double>(frame.matrix[12]) - frame.position[0]);
            frame.matrix[13] = static_cast<float>(
                static_cast<long double>(frame.matrix[13]) - frame.position[1]);
            depth = static_cast<long double>(frame.matrix[14]) - frame.position[2];
        } else depth = frame.matrix[14];
    } else depth = frame.matrix[14];
    frame.poseMirrored = incoming.mirrored;
    if (frame.poseMirrored) {
        frame.flags = 0x401u;
        FlipAxis(frame.matrix[8]); FlipAxis(frame.matrix[9]); FlipAxis(frame.matrix[10]);
    }
    frame.position[2] = static_cast<float>(depth);
    StoreRaw(frame.position[1], Bits(frame.matrix[13]));
    StoreRaw(frame.position[0], Bits(frame.matrix[12]));
    StoreRaw(frame.matrix[12], 0u);
    StoreRaw(frame.matrix[13], 0u);
    StoreRaw(frame.matrix[14], 0u);
    return true;
}

void CarRenderConn::SubmitRenderFrame(RenderDispatchFrame& frame,
                                     volatile CarRenderArguments& incoming) {
    auto& state = *frame.state;
    auto* renderer = reinterpret_cast<RendererState*>(frame.renderer);
    auto draw = [&](bool repeated) {
        const unsigned count = renderer->lod;
        const unsigned mirrored = repeated ? incoming.mirrored : frame.poseMirrored;
        unsigned scale = 0x3f800000u;
        if (repeated) {
            const float rounded = static_cast<float>(static_cast<int>(count));
            scale = Bits(rounded);
        }
        render::SceneView* view = incoming.view;
        const bool drawn = RenderCarView(reinterpret_cast<CarRenderInfoConstruction*>(frame.renderer), view, frame.position,
            frame.matrix, state.tireMatrices, state.brakeMatrices,
            static_cast<int>(reinterpret_cast<unsigned>(state.tireMatrices)),
            frame.flags, 0, static_cast<int>(mirrored), scale,
            static_cast<int>(count), repeated ? 0 : static_cast<int>(count));
        // Repeated mode reloads the original first formal after the callback;
        // the normal branch retains the view it passed to Render.
        if (drawn && (repeated ? incoming.view : view)->index <= 3)
            state.drawnStamp = ::nfs::render::ReadRenderFrameStampVolatile();
    };
    if ((*reinterpret_cast<const volatile unsigned char*>(&state.flags) & 4u) != 0) {
        int passes = Global<volatile int>(NFS_AT(bss_009B09B4));
        if (passes != 0) {
            if (passes <= 0) return;
            int index = 0;
            do {
                draw(true);
                ++index;
                passes = Global<volatile int>(NFS_AT(bss_009B09B4));
            } while (index < passes);
            return;
        }
    }
    draw(false);
}

void CarRenderConn::RenderIncoming(volatile CarRenderArguments& incoming) {
    auto* owner = this;
    auto* state = reinterpret_cast<CarDispatchState*>(owner);
    if (state->framePending || state->lifecycle != 3) return;
    const unsigned frameStamp = owner->BeginRenderFrame();
    render::SceneView* heldView = incoming.view;
    // 750E5F/65/6B: read the frame, then the original view cell, then
    // publish the stamp. The incoming cell may alias the connection.
    state->frameStamp = frameStamp;
    asm volatile("" : "+r"(owner), "+r"(state), "+r"(heldView) : : "memory");
    RenderDispatchFrame frame(owner, state, heldView);
    if (!owner->AcceptRenderView(frame, incoming)) return;
    if (!owner->PrepareRenderPose(frame, incoming)) return;
    owner->SubmitRenderFrame(frame, incoming);
}

void CarRenderConn::FetchIncoming(const volatile unsigned& stepBits) {
    auto* owner = this;
    auto* state = reinterpret_cast<CarDispatchState*>(owner);
    const unsigned drawn = state->drawnStamp;
    bool visible = drawn >= state->frameStamp && drawn != 0;
    if (!visible) visible = static_cast<unsigned char>(sweep19::EitherGlobalMatches_744c00(owner)) != 0;
    struct FetchDispatch {
        CarRenderConn* owner;
        CarDispatchState* state;
        const volatile unsigned* actualStep;
        alignas(4) unsigned char packet[0xa0];
        volatile bool completed;
    } operation;
    operation.owner = owner;
    operation.state = state;
    operation.actualStep = &stepBits;
    operation.completed = false;
    ConstructCarServicePacket(reinterpret_cast<CarServicePacket*>(operation.packet),
        static_cast<unsigned char>(visible), Bits(state->nearestDistance));
    // Native state 0 (8E49A8) becomes live only after the packet constructor.
    // Its exceptional cleanup publishes the base table; normal returns keep
    // the constructed packet, including when Hide is the selected operation.
    auto service = [](void* payload) {
        auto& fetch = *static_cast<FetchDispatch*>(payload);
        const unsigned reply = sim::Sim_Connection_Service(
            fetch.owner, reinterpret_cast<unsigned>(fetch.packet));
        if (static_cast<unsigned char>(reply) == 0) {
            fetch.owner->SetHidden(1);
        } else {
            const unsigned flags = fetch.state->flags;
            if (flags & 1u) fetch.state->flags = flags & ~1u;
            UpdateCarRenderConnection(fetch.owner,
                reinterpret_cast<RenderFrameState*>(fetch.packet), *fetch.actualStep);
        }
        fetch.completed = true;
    };
    auto unwind = [](void* payload) {
        auto& fetch = *static_cast<FetchDispatch*>(payload);
        if (!fetch.completed) {
            auto* const packet = reinterpret_cast<CarServicePacket*>(fetch.packet);
            sim::PacketDispatch::RestoreBaseTable(packet->table);
        }
    };
    platform::RunWithRuntimeCleanup(service, unwind, &operation);
}

namespace {
__attribute__((noipa)) void RenderIncoming(CarRenderConn* owner,
                                          volatile CarRenderArguments* incoming) {
    owner->RenderIncoming(*incoming);
}
}
__attribute__((naked, noipa)) void NFS_THISCALL RenderCarRenderConnection(
    CarRenderConn*, render::SceneView*, unsigned) {
    asm volatile(
        "pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "leal 8(%%ebp),%%eax; pushl %%eax; pushl %%ecx;"
        "call %P[render]; addl $8,%%esp; leave;"
        ".cfi_restore %%ebp; .cfi_def_cfa %%esp,4; ret $8"
        : : [render] "i"(&RenderIncoming) : "memory");
}
__attribute__((noipa)) void NFS_THISCALL FetchCarRenderConnection(
    CarRenderConn* owner, unsigned stepBits) {
    owner->FetchIncoming(*reinterpret_cast<const volatile DispatchWord*>(&stepBits));
}
}  // namespace nfs::car
NFS_BIND_CODE(0x00750e20, nfs::car::RenderCarRenderConnection);
NFS_DIAGNOSTIC_CODE(0x00750e20, nfs::car::RenderCarRenderConnection);
NFS_BIND_CODE(0x00756660, nfs::car::FetchCarRenderConnection);
NFS_DIAGNOSTIC_CODE(0x00756660, nfs::car::FetchCarRenderConnection);
