#include "game/message/events/roadblock_event_name.h"
#include "game/attrib/keys/pursuit_stat_names.h"
#include "core/hash.h"
#include "game/ai/pursuit/aicopmanager.h"
#include "game/ai/pursuit/cop_manager_interfaces.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/containers/linked_list.h"
#include "game/math/legacy/rawmath.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai { void NFS_THISCALL IncValue_5edb50(void*, const char*); }
namespace nfs::frontend { void NFS_THISCALL Hermes_Message_Deliver(void*); }
namespace nfs::message { unsigned* MReqRoadBlock__GetKind(unsigned*); }
namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }

namespace nfs::ai {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
using Find = void* NFS_THISCALL(void*, unsigned);
using Deliver = void NFS_THISCALL(void*);
using IncValue = void NFS_THISCALL(void*, const char*);
using GetValue = long double NFS_THISCALL(void*, const char*);
using Kind = unsigned*(unsigned*);
using Normalize = float*(const float*, float*);
float Narrow(long double value) { volatile float cell = value; return cell; }
void CopyPoint(float* to, const void* from) {
    unsigned words[3];
    __builtin_memcpy(words, from, sizeof words);
    StoreWord(to, 0, words[0]);
    StoreWord(to, 4, words[1]);
    StoreWord(to, 8, words[2]);
}
}  // namespace

struct AICopManager::RoadblockUpdate {
    AICopManager* manager;
    containers::NodeList completed;
    containers::RingLinks* head;
    bool armed;
};

void AICopManager::ReportRoadblockDodge(void* roadblock, void* owner) {
    cop::TableOf<cop::RoadblockTable>(roadblock).dodge(roadblock, 1u);
    cop::TableOf<cop::RoadblockOwnerTable>(owner).dodged(owner);
    Named<IncValue>(&IncValue_5edb50)(
        static_cast<void*>(::nfs::attrib::GameplayManager::Current()), ::nfs::attrib::pursuit_stat_names::RoadblocksDodged());
    const unsigned tag = ::nfs::HashString_5cc240(::nfs::message::RoadblockDodgedEventName());
    unsigned kind = 0u;
    Named<Kind>(&message::MReqRoadBlock__GetKind)(&kind);
    unsigned notice[5] = {kind, tag, 0x14u, 0u, 0u};
    Named<Deliver>(&frontend::Hermes_Message_Deliver)(notice);

    if (cop::TableOf<cop::RoadblockTable>(roadblock).spikes(roadblock) <= 0) {
        return;
    }
    const long double value = CodeAt<GetValue>(0x005edbc0u)(
        static_cast<void*>(::nfs::attrib::GameplayManager::Current()), ::nfs::attrib::pursuit_stat_names::SpikeStripsDodged());
    const float zero = NFS_OBJ(sharedFloatZero);
    // Native43a0d4 compares the wide return before the DWORD store43a0ef.
    const float dodged = zero > value ? zero : Narrow(value);
    if (MayTrackPursuitStatistics()) {
        const int count = cop::TableOf<cop::RoadblockTable>(roadblock).spikes(roadblock);
        ::nfs::attrib::GameplayManager::Current()->TrackValue(
            ::nfs::attrib::pursuit_stat_names::SpikeStripsDodged(), Narrow(static_cast<long double>(count) + dodged));
    }
    const int reported = cop::TableOf<cop::RoadblockTable>(roadblock).spikes(roadblock);
    cop::TableOf<cop::RoadblockOwnerTable>(owner).spikesDodged(owner, static_cast<unsigned>(reported));
}

void AICopManager::InspectRoadblock(void* roadblock) {
    if (cop::TableOf<cop::RoadblockTable>(roadblock).dodged(roadblock)) {
        return;
    }
    void* const owner = cop::TableOf<cop::RoadblockTable>(roadblock).owner(roadblock);
    void* const subject = owner == nullptr ? nullptr :
        cop::TableOf<cop::RoadblockOwnerTable>(owner).subject(owner);
    if (subject == nullptr) {
        return;
    }
    float source[3], target[3], facing[3];
    CopyPoint(source, static_cast<cop::SubjectView*>(subject)->position);
    CopyPoint(target, cop::TableOf<cop::RoadblockTable>(roadblock).position(roadblock));
    const float* const axis = cop::TableOf<cop::RoadblockTable>(roadblock).direction(roadblock);
    float heading[3];
    heading[0] = Narrow(static_cast<long double>(target[0]) - source[0]);
    heading[1] = Narrow(static_cast<long double>(target[1]) - source[1]);
    CopyPoint(facing, axis);
    heading[2] = Narrow(static_cast<long double>(target[2]) - source[2]);
    Named<Normalize>(&math::NormaliseIntoGated)(heading, heading);
    // Native43a020..43a040 keeps products and sums wide through the compare.
    const long double along =
        (static_cast<long double>(facing[2]) * heading[2] +
         static_cast<long double>(facing[1]) * heading[1]) +
        static_cast<long double>(heading[0]) * facing[0];
    if (along < NFS_OBJ(sharedFloatZero)) {
        ReportRoadblockDodge(roadblock, owner);
    }
}

void AICopManager::RunRoadblockUpdate(void* payload) {
    auto& update = *static_cast<RoadblockUpdate*>(payload);
    AICopManager& manager = *update.manager;
    auto* head = update.head;
    cop::Links* cursor = manager.roadblocks.head->next;
    while (cursor != manager.roadblocks.head) {
        void* const roadblock = reinterpret_cast<cop::UnitNode*>(cursor)->unit;
        if (cop::TableOf<cop::RoadblockTable>(roadblock).units(roadblock) == 0) {
            void* const stored = roadblock;
            auto* const node = static_cast<containers::RingLinks*>(
                containers::NodeList::CreateWordNode(1u, head, head->previous, &stored));
            update.completed.AddSize(1u);
            auto* const insertionHead = head;
            head = update.completed.head;
            update.head = head;
            insertionHead->previous = node;
            static_cast<containers::RingLinks*>(node->previous)->next = node;
        }
        manager.InspectRoadblock(roadblock);
        cursor = cursor->next;
    }

    void* node = head->next;
    while (node != head) {
        void* const roadblock = reinterpret_cast<void*>(
            static_cast<containers::RingValueNode*>(node)->value);
        cop::TableOf<cop::RoadblockTable>(roadblock).finish(roadblock);
        void* const release = Named<Find>(&stl::SortedFindValue8)(
            cop::Registry(roadblock), CodeAddress(0x004028f0u));
        if (release != nullptr) {
            cop::TableOf<cop::UpdateReleaseTable>(release).release(release);
        }
        void* const board = &manager.field_2c;
        cop::TableOf<cop::PursuitBoardTable>(board).detach(board, roadblock);
        node = static_cast<containers::RingLinks*>(node)->next;
    }

    node = head->next;
    head->next = head;
    update.armed = false;
    head->previous = head;
    while (node != head) {
        void* const next = static_cast<containers::RingLinks*>(node)->next;
        memory::PoolFree(node, 12u, nullptr);
        node = next;
    }
    memory::PoolFree(head, 12u, nullptr);
}

void AICopManager::UnwindRoadblockUpdate(void* payload) {
    auto& update = *static_cast<RoadblockUpdate*>(payload);
    if (update.armed) {
        update.armed = false;
        // Native868d80 invokes the already-owned one-state list destructor.
        reinterpret_cast<CopRequestRing*>(&update.completed)->DestroyRoadblockStorage();
    }
}

void AICopManager::UpdateRoadblocks() {
    RoadblockUpdate update;
    update.manager = this;
    update.completed.head = static_cast<containers::RingLinks*>(containers::NodeList::CreateSentinel(12u));
    update.completed.size = 0u;
    update.head = update.completed.head;
    update.armed = true;
    platform::RunWithRuntimeCleanup(RunRoadblockUpdate, UnwindRoadblockUpdate, &update);
}

void NFS_THISCALL UpdateRoadBlocks_439ee0(void* self) {
    static_cast<AICopManager*>(self)->UpdateRoadblocks();
}
}  // namespace nfs::ai
NFS_BIND_CODE(0x00439ee0, nfs::ai::UpdateRoadBlocks_439ee0);
NFS_DIAGNOSTIC_CODE(0x00439ee0, nfs::ai::UpdateRoadBlocks_439ee0);
