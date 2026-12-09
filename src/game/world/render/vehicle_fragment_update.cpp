#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/world/render/vehicle_fragment_connection.h"
#include "core/hook.h"
#include "game/world/render/world_model.h"

#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::world {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
struct __attribute__((may_alias)) FragmentVisibilityRequest {
    unsigned volatile table;
    unsigned char visible;
    unsigned char unknown05[3];
    float amount;
};
static_assert(sizeof(FragmentVisibilityRequest) == 0xc);
static_assert(offsetof(FragmentVisibilityRequest, amount) == 8);
}

struct VehicleFragmentConnection::Frame {
    VehicleFragmentConnection* owner;
    FragmentVisibilityRequest request;
    volatile int stage = -1;
};

void VehicleFragmentConnection::ReleaseFrame(void* payload) {
    auto& frame = *static_cast<Frame*>(payload);
    if (frame.stage < 0) return;
    frame.stage = -1;
    frame.request.table = NFS_AT(simulationPacketBaseDispatch);
}

void VehicleFragmentConnection::RunFrame(void* payload) {
    UpdateFrame(payload);
    static_cast<Frame*>(payload)->stage = -1;
}

void VehicleFragmentConnection::Update() {
    Frame frame;
    frame.owner = this;
    platform::RunWithRuntimeCleanup(RunFrame, ReleaseFrame, &frame);
}

void VehicleFragmentConnection::UpdateFrame(void* payload) {
    auto& frame = *static_cast<Frame*>(payload);
    auto* const owner = frame.owner;
    WorldModel* const model = owner->model;
    unsigned char visible = 0;
    if (model != nullptr) {
        const unsigned last = *reinterpret_cast<volatile unsigned*>(
            &model->lastRenderedFrame);
        const unsigned limit = *reinterpret_cast<volatile unsigned*>(
            &model->distanceFrame);
        if (last >= limit && *reinterpret_cast<volatile unsigned*>(
                &model->distanceFrame) != 0) visible = 1;
    }
    frame.request.amount = model != nullptr ? model->nearestDistance
                                            : NFS_OBJ(sharedFloatZero);
    frame.request.table = NFS_AT(rdata_008B47C0, 0x18);
    frame.request.visible = visible;
    frame.stage = 0;
    if ((owner->connection.Service(
            reinterpret_cast<unsigned>(&frame.request)) & 0xffu) != 0) {
        owner->UpdateModel();
        return;
    }
    WorldModel* const owned = owner->model;
    if (owned != nullptr) owned->hasTransform = 0;
}

unsigned VehicleFragmentConnection::ServicePacketSize() { return sizeof(FragmentVisibilityRequest); }
}  // namespace nfs::world

NFS_BIND_CODE(0x007367b0, nfs::world::VehicleFragmentConnection::ServicePacketSize);
NFS_DIAGNOSTIC_CODE(0x007367b0, nfs::world::VehicleFragmentConnection::ServicePacketSize);
