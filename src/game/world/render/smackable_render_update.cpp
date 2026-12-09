#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/world/original_data/world_object_slots.h"
#include "game/memory/pools/slotpool.h"
#include "core/hook.h"
#include "game/world/render/smackable_render_connection.h"
#include "game/world/render/world_model.h"
#include "game/memory/pools/objpool.h"
#include "core/original.h"
#include "core/opaque.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"
namespace nfs::math {
void CopyMatrix4x4_444fe0(void*, const void*);
void* eMulVector(void*, const void*, const void*);
}
namespace nfs::world {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
struct __attribute__((may_alias)) RenderVisibilityRequest {
    unsigned volatile table;
    unsigned char visible;
    unsigned char unknown05[3];
    float amount;
    unsigned flags;
};
static_assert(sizeof(RenderVisibilityRequest) == 0x10);
static_assert(offsetof(RenderVisibilityRequest, amount) == 8);
static_assert(offsetof(RenderVisibilityRequest, flags) == 0xc);
}
struct SmackableRenderConnection::Frame {
    SmackableRenderConnection* owner;
    RenderVisibilityRequest request;
    void* allocated;
    volatile int stage = -1;
};
void SmackableRenderConnection::ReleaseFrameCredit(void* payload) {
    auto& frame = *static_cast<Frame*>(payload);
    const int stage = frame.stage;
    frame.stage = stage > 0 ? 0 : -1;
    if (stage > 0) memory::ObjPool::ReleaseObjectTo(
        reinterpret_cast<memory::ObjPool*>(WorldModelPool()), frame.allocated);
    else if (stage == 0) frame.request.table = NFS_AT(simulationPacketBaseDispatch);
}
void SmackableRenderConnection::ReleaseFrame(void* payload) {
    if (static_cast<Frame*>(payload)->stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseFrameCredit, ReleaseFrame, payload);
}
void SmackableRenderConnection::RunFrame(void* payload) {
    UpdateFrame(payload);
    static_cast<Frame*>(payload)->stage = -1;
}
void SmackableRenderConnection::Update() {
    Frame frame;
    frame.owner = this;
    platform::RunWithRuntimeCleanup(RunFrame, ReleaseFrame, &frame);
}

void SmackableRenderConnection::UpdateFrame(void* payload) {
    auto& frame = *static_cast<Frame*>(payload);
    auto* const smackablerenderconn = frame.owner;
    void* const self = smackablerenderconn;
    if (smackablerenderconn->reference.record == nullptr) {
        return;
    }
    unsigned char* const matrix = static_cast<unsigned char*>(self) + 0x50;
    math::CopyMatrix4x4_444fe0(matrix, smackablerenderconn->reference.record);
    float moved[4];
    math::eMulVector(
        moved, smackablerenderconn->reference.record,
        static_cast<unsigned char*>(self) + 0x40);
    const float x = smackablerenderconn->matrix[12];
    const float y = smackablerenderconn->matrix[13];
    const float z = smackablerenderconn->matrix[14];
    smackablerenderconn->matrix[12] = moved[0] + x;
    smackablerenderconn->matrix[13] = moved[1] + y;
    smackablerenderconn->matrix[14] = moved[2] + z;
    smackablerenderconn->matrix[15] = 1.0f;

    float value = NFS_OBJ(sharedFloatZero);
    unsigned char flag = 0;
    WorldModel* const model = smackablerenderconn->model;
    if (model != nullptr && model->hasTransform != 0) {
        value = model->nearestDistance;
        const unsigned limit = static_cast<unsigned>(model->distanceFrame);
        flag = (model->lastRenderedFrame >= limit && limit != 0) ? 1 : 0;
    }
    auto* const packet = &frame.request;
    packet->table = NFS_AT(rdata_008B480C);
    packet->visible = flag;
    packet->amount = value;
    packet->flags = 0x00ffffffu;
    frame.stage = 0;
    if ((smackablerenderconn->connection.Service(reinterpret_cast<unsigned>(packet)) & 0xffu) == 0u) {
        WorldModel* const doomed = smackablerenderconn->model;
        if (doomed == nullptr) {
            return;
        }
        doomed->Destroy();
        memory::ObjPool::ReleaseObjectTo(reinterpret_cast<memory::ObjPool*>(WorldModelPool()), doomed);
        smackablerenderconn->model = nullptr;
        return;
    }
    if (smackablerenderconn->model == nullptr) {
        void* made;
        if (smackablerenderconn->modelTree != nullptr &&
            smackablerenderconn->modelTreeIndex != 0) {
            made = reinterpret_cast<::nfs::memory::SlotPool*>(
                NFS_OBJ(worldModelPool))->Allocate();
            frame.allocated = made;
            frame.stage = 1;
            if (made != nullptr) {
                const unsigned index = smackablerenderconn->modelTreeIndex;
                void* const tree = smackablerenderconn->modelTree;
                const unsigned flags = 1;
                made = WorldModel::InitializeFromTree(made, tree, index, flags);
            }
        } else {
            made = reinterpret_cast<::nfs::memory::SlotPool*>(
                NFS_OBJ(worldModelPool))->Allocate();
            frame.allocated = made;
            frame.stage = 2;
            if (made != nullptr) {
                const unsigned name = smackablerenderconn->modelName;
                const void* const sourceMatrix = nullptr;
                const unsigned flags = 1;
                made = WorldModel::InitializeFromName(made, name, sourceMatrix, flags);
            }
        }
        frame.stage = 0;
        smackablerenderconn->model = static_cast<WorldModel*>(made);
    }
    // A failed allocation leaves null here and the original writes through
    // it all the same; the barrier keeps GCC from reasoning about it.
    WorldModel* const owned = ::nfs::Opaque(smackablerenderconn->model);
    owned->childMask = packet->flags;
    ::nfs::Opaque(smackablerenderconn->model)->SetMatrix(matrix);
}


unsigned SmackableRenderConnection::ServicePacketSize() { return sizeof(RenderVisibilityRequest); }
}  // namespace nfs::world

NFS_BIND_CODE(0x007368f0, nfs::world::SmackableRenderConnection::ServicePacketSize);
NFS_DIAGNOSTIC_CODE(0x007368f0, nfs::world::SmackableRenderConnection::ServicePacketSize);
