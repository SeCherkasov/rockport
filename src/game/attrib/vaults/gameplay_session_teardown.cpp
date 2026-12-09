#include "game/race/status/race_publication.h"
#include "game/world/legacy/rain.h"
#include "game/world/collision/collision_world_publication.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/world/collision/collision_world_state.h"
#include "game/attrib/vaults/gameplay_vault.h"
#include "game/race/parameters/custom_race.h"
#include "game/race/database/race_database.h"

#include "core/original.h"
#include "core/original_data/shared/objects.h"


namespace nfs::attrib {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}

void GameplayManager::Empty() {
    UnspawnAllCharacters();
    ClearStockCars();
    for (unsigned index = 0, offset = 0; index < VaultCount();
         ++index, offset += sizeof(GameplayVault)) {
        GameplayVault* const vault = VaultAtOffset(offset);
        if (vault->image == nullptr) {
            continue;
        }
        vault->Deactivate();
    }
    UnspawnIcons();
    using Node = stl::TreeNode<stl::Node18::Value>;
    using Tree = stl::Tree<stl::Node18::Value>;
    Tree::ReleaseSubtree<stl::Node18>(tree_138.head->parent);
    Node* head = tree_138.head;
    head->parent = head;
    head = tree_138.head;
    tree_138.size = 0;
    head->left = head;
    head = tree_138.head;
    head->right = head;
    CompactHeapBlocks();
    world::CollisionWorldState::RemoveRegisteredWord(::nfs::world::CollisionWorld().root,
        CodeAddress<void*>(0x005eed60u));
    auto* const database = Global<race::RaceDatabase*>(::nfs::race::PublishedRaceDatabase::Address());
    auto* const custom = reinterpret_cast<race::CustomRace*>(database->currentRace);
    if (custom != nullptr && custom->owned != 0) {
        database->RemoveCustomRace(custom);
    }
    database->currentRace = nullptr;
    database->currentRaceMode = 0;
    field_74 = 0;
    field_11c = 0;
    field_118 = 0;
    world::Rain::SetIntensityOverrideBits(0);
}

}  // namespace nfs::attrib
