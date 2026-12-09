#include "game/race/status/race_publication.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/attrib/vaults/gameplay_entry_refs.h"
#include "game/attrib/vaults/gameplay_records.h"

#include "core/hash.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::message {
template<unsigned GetKind>
void* NFS_THISCALL MakeMessage(void*, unsigned, unsigned);
void* NFS_THISCALL Post_654af0(void*, unsigned);
}

namespace nfs::attrib {
namespace {
struct MilestoneProgressMessage {
    unsigned kind;
    unsigned unk_04;
    unsigned bytes;
    unsigned unk_0c;
    const char* name;
    unsigned valueBits;
};
struct __attribute__((may_alias)) GameplayStatus {
    unsigned char unk_00[0x1960];
    void* activity;
};
static_assert(sizeof(MilestoneProgressMessage) == 0x18);
static_assert(offsetof(MilestoneProgressMessage, valueBits) == 0x14);
static_assert(offsetof(GameplayStatus, activity) == 0x1960);

bool ImprovesBest(unsigned valueBits, const MilestoneTrackingState& state) {
    unsigned short comparison;
    // Keep the original FCOMP, including its unordered and exception behavior.
    // The encoded argument remains untouched on the unset-best fast path.
    asm volatile("flds %1\n\tfcomps %2\n\tfnstsw %%ax"
        : "=a"(comparison) : "m"(valueBits), "m"(state.bestBits) : "st", "memory");
    return (state.flags & 1u) != 0
        ? (comparison & 0x4100u) == 0
        : (comparison & 0x0500u) == 0x0100u;
}
}

void GameplayManager::TrackValueEncoded(const char* name, unsigned valueBits) {
    const unsigned hash = HashString(name);
    stl::TreeNode<stl::Node24::Value>* found;
    Tree98().Find<stl::Node24>(&found, &hash);
    auto& state = *reinterpret_cast<MilestoneTrackingState*>(&found->value.rest[0]);
    const bool unset = state.bestBits == 0xbf800000u;
    state.valueBits = valueBits;
    if (!unset && !ImprovesBest(valueBits, state)) {
        return;
    }
    state.bestBits = valueBits;
    MilestoneProgressMessage notification;
    void* const built = message::MakeMessage<0x005dd5f0u>(&notification,
        reinterpret_cast<unsigned>(name), valueBits);
    message::Post_654af0(built, 0x20d60dbfu);
    auto* const status = *reinterpret_cast<GameplayStatus**>(::nfs::race::PublishedRaceStatus::Address());
    if (status == nullptr || status->activity != nullptr) {
        return;
    }
    unsigned cursor = reinterpret_cast<unsigned>(field_a8);
    unsigned end = cursor + field_a4 * sizeof(MilestoneRecord);
    for (;;) {
        MilestoneRecord* entry = nullptr;
        while (cursor < end) {
            auto* const candidate = reinterpret_cast<MilestoneRecord*>(cursor);
            if (candidate->IsTracking()) {
                entry = candidate;
                break;
            }
            cursor += sizeof(MilestoneRecord);
        }
        if (entry == nullptr) {
            return;
        }
        if (entry->nameHash == state.collectionKey) {
            entry->TrackEncoded(valueBits);
        }
        end = reinterpret_cast<unsigned>(field_a8) + field_a4 * sizeof(MilestoneRecord);
        cursor = reinterpret_cast<unsigned>(entry) + sizeof(MilestoneRecord);
    }
}

}  // namespace nfs::attrib
