#include "game/frontend/map/world_icon_latch.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/race/icons/world_icon.h"

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend { void Release_51fa30(); }

namespace nfs::attrib {

void GameplayManager::RemoveIcon(unsigned index) {
    if (field_2bc == 0) {
        return;
    }
    void* const icon = field_2c4[index];
    if (icon != nullptr) {
        if (icon == *reinterpret_cast<void**>(NFS_ADDR(::nfs::frontend::LatchedWorldIconSlot()))) {
            frontend::Release_51fa30();
        }
        auto* const current = static_cast<race::WorldIcon*>(field_2c4[index]);
        if (current != nullptr) {
            current->Destroy(1);
        }
        // Destruction can change the table; publish through its current owner.
        field_2c4[index] = nullptr;
    }
    const unsigned count = field_2bc;
    if (index + 1u < count) {
        const unsigned split = field_2c0;
        void** const icons = field_2c4;
        if (index + 1u >= split) {
            icons[index] = icons[count - 1u];
        } else {
            icons[index] = icons[split - 1u];
            const unsigned currentCount = field_2bc;
            const unsigned currentSplit = field_2c0;
            if (currentCount > currentSplit) {
                void** const currentIcons = field_2c4;
                currentIcons[currentSplit - 1u] = currentIcons[currentCount - 1u];
            }
        }
    }
    if (index < field_2c0) {
        --field_2c0;
    }
    --field_2bc;
}

void GameplayManager::RemoveMatchingIcons(unsigned kind) {
    unsigned index = 0;
    while (index < field_2bc) {
        const auto* const icon = static_cast<const race::WorldIcon*>(field_2c4[index]);
        if ((icon->flags & 0x10u) != 0 && icon->kind == kind) {
            RemoveIcon(index);
        } else {
            ++index;
        }
    }
}

void GameplayManager::RemoveIconByValue(unsigned value) {
    const unsigned count = field_2bc;
    if (count == 0) {
        return;
    }
    void* const* const icons = field_2c4;
    for (unsigned index = 0; index < count; ++index) {
        if (reinterpret_cast<unsigned>(icons[index]) == value) {
            RemoveIcon(index);
            return;
        }
    }
}

void GameplayManager::RemoveAllIcons() {
    while (field_2bc != 0) {
        RemoveIcon(0);
    }
}

}  // namespace nfs::attrib
