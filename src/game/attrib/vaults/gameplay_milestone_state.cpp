#include "game/attrib/vaults/gameplay_milestone_state.h"
#include "game/attrib/vaults/gameplay_manager.h"

namespace nfs::attrib {
namespace {

using TrackingTree = stl::Tree<stl::Node24::Value>;
using TrackingNode = stl::TreeNode<stl::Node24::Value>;

static_assert(offsetof(TrackingNode, value) == 0xc);
static_assert(offsetof(TrackingNode, value) +
    offsetof(stl::Node24::Value, rest) == 0x10);
static_assert(sizeof(stl::Node24::Value::rest) == sizeof(SavedMilestoneState));

SavedMilestoneState& State(TrackingNode* node) {
    return *reinterpret_cast<SavedMilestoneState*>(node->value.rest);
}

}  // namespace

void GameplayManager::NotifyPursuitStarted() {
    TrackingNode* node = Tree98().head->left;
    while (node != Tree98().head) {
        SavedMilestoneState& state = State(node);
        if ((*reinterpret_cast<const unsigned char*>(&state.flags) & 2u) != 0) {
            state.secondaryValueBits = 0xbf800000u;
            state.valueBits = 0xbf800000u;
        }
        TrackingTree::Next<stl::Node24>(&node);
    }
}

void GameplayManager::LoadMilestoneInfo(const SavedMilestoneState* source,
                                        unsigned count) {
    ResetMilestoneTracking();
    while (count != 0) {
        TrackingNode* found;
        Tree98().Find<stl::Node24>(&found, &source->collectionKey);
        if (found != Tree98().head) {
            SavedMilestoneState& state = State(found);
            state.secondaryValueBits = source->secondaryValueBits;
            state.valueBits = source->valueBits;
        }
        ++source;
        --count;
    }
}

unsigned GameplayManager::SaveMilestoneInfo(SavedMilestoneState* destination) const {
    const auto& tree = *reinterpret_cast<const TrackingTree*>(&treeAllocator_98);
    TrackingNode* node = tree.head->left;
    while (node != tree.head) {
        const SavedMilestoneState& state = State(node);
        // These are separate read/store pairs: the output may alias the tree.
        destination->collectionKey = state.collectionKey;
        destination->valueBits = state.valueBits;
        destination->secondaryValueBits = state.secondaryValueBits;
        destination->flags = state.flags;
        ++destination;
        TrackingTree::Next<stl::Node24>(&node);
    }
    return treeSize_a0;
}

}  // namespace nfs::attrib
