#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/world/vehicles/world_body_connection.h"
#include "game/math/transforms/identity_transform.h"
#include "game/world/vehicles/world_service_packet_size.h"
#include "core/hook.h"
#include "game/world/collision/world_connection_record.h"
#include "core/fill.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"
#include <cstring>

namespace nfs::math {
void PermuteMatrixAxes(float* destination, const float* source);
}  // namespace nfs::math

namespace nfs::world {
namespace {
// Only the body connection's observed view of the shared server record.
struct __attribute__((may_alias)) BodyMotion {
    unsigned matrixBits[16];
    float volatile position[3];
    unsigned unknown4c;
    float volatile velocity[3];
    unsigned unknown5c;
    float volatile elapsed;
};
struct __attribute__((may_alias)) BodyPlaceRequest {
    unsigned volatile table;
    unsigned matrixBits[16];
    float position[3];
    unsigned trailingScratch;
};
static_assert(offsetof(BodyMotion, position) == 0x40);
static_assert(offsetof(BodyMotion, velocity) == 0x50);
static_assert(offsetof(BodyMotion, elapsed) == 0x60);
static_assert(offsetof(BodyPlaceRequest, position) == 0x44);
// The native size slot excludes the last scratch word.
static_assert(offsetof(BodyPlaceRequest, trailingScratch) == 0x50);
static_assert(sizeof(BodyPlaceRequest) == 0x54);
typedef unsigned RawWord __attribute__((may_alias));
BodyMotion* Motion(WorldConnectionRecord* record) {
    return reinterpret_cast<BodyMotion*>(record);
}
inline long double Wide(float value) { return value; }
inline float Narrow(long double wide) {
    volatile float slot = static_cast<float>(wide);
    return slot;
}
WorldBodyConnection* OwnerOf(WorldBodyLink* link) {
    const unsigned address = reinterpret_cast<unsigned>(link);
    return reinterpret_cast<WorldBodyConnection*>(address != 0u ? address - 0x10u : 0u);
}
WorldBodyLink& BodyHead() {
    return *reinterpret_cast<WorldBodyLink*>(NFS_AT(bss_009B3A6C));
}
}  // namespace

struct WorldBodyConnection::Frame {
    WorldBodyConnection* body;
    const volatile float* step;
    BodyPlaceRequest request;
    volatile int stage = -1;
};
void WorldBodyConnection::ReleaseRequest(void* payload) {
    auto& frame = *static_cast<Frame*>(payload);
    const int stage = frame.stage;
    frame.stage = -1;
    if (stage == 0) frame.request.table = NFS_AT(simulationPacketBaseDispatch);
}

void WorldBodyConnection::Update(float step) { UpdateArgument(step); }
void WorldBodyConnection::UpdateEncoded(unsigned stepBits) {
    float step;
    std::memcpy(&step, &stepBits, sizeof(step));
    UpdateArgument(step);
}
void WorldBodyConnection::UpdateArgument(const volatile float& step) {
    Frame frame;
    frame.body = this;
    frame.step = &step;
    platform::RunWithRuntimeCleanup(UpdateFrame, ReleaseRequest, &frame);
}

void WorldBodyConnection::UpdateFrame(void* payload) {
    auto& frame = *static_cast<Frame*>(payload);
    WorldBodyConnection* const body = frame.body;
    BodyPlaceRequest& request = frame.request;
    request.table = NFS_AT(rdata_008B5B34);
    CopyWords(request.matrixBits, ::nfs::math::IdentityTransform(), 0x10u);
    frame.stage = 0;
    const unsigned char served = static_cast<unsigned char>(
        body->connection.Service(reinterpret_cast<unsigned>(&request)));
    BodyMotion* const holder = Motion(body->record);
    if (served == 0) {
        auto* const velocityBits = reinterpret_cast<volatile RawWord*>(holder->velocity);
        velocityBits[0] = 0;
        velocityBits[1] = 0;
        velocityBits[2] = 0;
        *reinterpret_cast<volatile RawWord*>(&Motion(body->record)->elapsed) = 0;
        frame.stage = -1;
        return;
    }

    // Keep the former position as raw words across the permutation callback.
    const auto* const positionBits = reinterpret_cast<const volatile RawWord*>(holder->position);
    const unsigned oldSecondBits = positionBits[1];
    const unsigned oldFirstBits = positionBits[0];
    const unsigned oldThirdBits = positionBits[2];
    float wasFirst, wasSecond, wasThird;
    std::memcpy(&wasFirst, &oldFirstBits, 4);
    std::memcpy(&wasSecond, &oldSecondBits, 4);
    std::memcpy(&wasThird, &oldThirdBits, 4);
    math::PermuteMatrixAxes(reinterpret_cast<float*>(holder),
                           reinterpret_cast<const float*>(request.matrixBits));

    const float placedFirst = request.position[0];
    const float placedSecond = request.position[1];
    const unsigned placedThird = reinterpret_cast<const RawWord*>(request.position)[2];
    BodyMotion* const placed = Motion(body->record);
    placed->position[1] = -placedFirst;
    reinterpret_cast<volatile RawWord*>(placed->position)[0] = placedThird;
    placed->position[2] = placedSecond;

    BodyMotion* const kept = Motion(body->record);
    if (kept->elapsed > 0.0f) {
        const long double inverse = 1.0f / Wide(*frame.step);
        BodyMotion* const first = Motion(body->record);
        first->velocity[0] = Narrow((Wide(first->position[0]) - Wide(wasFirst)) * inverse);
        BodyMotion* const second = Motion(body->record);
        second->velocity[1] = Narrow((Wide(second->position[1]) - Wide(wasSecond)) * inverse);
        BodyMotion* const third = Motion(body->record);
        third->velocity[2] = Narrow((Wide(third->position[2]) - Wide(wasThird)) * inverse);
    }
    BodyMotion* const counted = Motion(body->record);
    counted->elapsed = Narrow(Wide(*frame.step) + Wide(counted->elapsed));
    frame.stage = -1;
}

void WorldBodyConnection::FetchData(unsigned stepBits) {
    FetchArgument(static_cast<const volatile unsigned&>(stepBits));
}
void WorldBodyConnection::FetchArgument(const volatile unsigned& stepBits) {
    WorldBodyConnection* body = OwnerOf(BodyHead().next);
    const unsigned capturedStep = stepBits;
    WorldBodyConnection* const sentinel = reinterpret_cast<WorldBodyConnection*>(
        reinterpret_cast<unsigned>(&BodyHead()) - 0x10u);
    while (body != sentinel) {
        body->UpdateEncoded(capturedStep);
        body = OwnerOf(body->link.next);
    }
}

unsigned WorldBodyServicePacketSize() { return offsetof(BodyPlaceRequest, trailingScratch); }
}  // namespace nfs::world

NFS_BIND_CODE(0x00768360, nfs::world::WorldBodyServicePacketSize);
NFS_DIAGNOSTIC_CODE(0x00768360, nfs::world::WorldBodyServicePacketSize);
