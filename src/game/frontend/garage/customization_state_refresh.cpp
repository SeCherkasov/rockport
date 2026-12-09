#include "game/containers/intrusive_list_disposal.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/garage/customization_state_detail.h"

namespace nfs::frontend {
using namespace customization_state;

void CarCustomizeManager::ReplayStagedChanges() {
    void* const anchor = &field_1b4;
    void* cursor = View(this)->field_1b4;
    for (;;) {
        auto* const node = cursor != nullptr
            ? reinterpret_cast<ChangeNode*>(reinterpret_cast<unsigned>(cursor) - 4u)
            : nullptr;
        const unsigned end = anchor != nullptr ? reinterpret_cast<unsigned>(anchor) - 4u : 0u;
        if (reinterpret_cast<unsigned>(node) == end)
            return;
        auto* const change = static_cast<Change*>(node->change);
        if (change->isSetting == 0) {
            void* const part = change->part;
            const unsigned index = change->partIndex;
            PublishPart(index, part);
        } else {
            const unsigned setting = change->setting;
            const unsigned index = change->settingIndex;
            if (setting == 7) {
                View(this)->field_150 = View(this)->field_150 | (1u << (index & 31u));
            } else {
                // Unchecked native indexing can reach beyond the seven level words.
                At<unsigned>(this, 0x134u + index * 4u) = setting;
            }
            Test_56f210(Record(this), Vehicle(this));
        }
        // The callback may rewrite this link; never prefetch it.
        cursor = node->next;
    }
}

void CarCustomizeManager::ClearStagedChangesAndRefresh() {
    auto& stagedChanges = reinterpret_cast<containers::IntrusiveObjectList&>(field_1b4);
    stagedChanges.Clear();
    RefreshGarage();
}

void CarCustomizeManager::RefreshGarage() {
    void* const database = CurrentDatabase();
    const unsigned char handle = CurrentCustomizationIndex(this);
    void* const record = RecordAt_56f100(database, handle);
    CopyWords(Record(this), record, 0x66);
    RideInfo ride;
    RideInfo::Initialize(&ride, 0xffffffffu, 0, 0, 0);
    // The database stays held, while the descriptor/key is read after construction.
    const unsigned key = CurrentCarKey(this);
    ::nfs::frontend::FEPlayerCarDB::BuildRideForPlayer(
        reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(database), key,
        0, &ride);
    Fill_56f2b0(Record(this), &ride);
    PublishRide(ride);
    ReplayStagedChanges();
}

} // namespace nfs::frontend
