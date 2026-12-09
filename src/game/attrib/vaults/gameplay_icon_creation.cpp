#include "game/attrib/vaults/gameplay_manager.h"
#include "game/race/icons/world_icon.h"

#include "game/memory/pools/fast_memory.h"
#include "platform/runtime_cleanup.h"

#include <cstring>

namespace nfs::attrib {
namespace {

struct IconConstruction {
    GameplayManager* manager;
    unsigned kind;
    const unsigned* position;
    unsigned headingBits;
    unsigned char marked;
    race::WorldIcon* storage;
    race::WorldIcon* result;
    bool armed;
};

void ReleaseFailedIcon(void* payload) {
    auto& operation = *static_cast<IconConstruction*>(payload);
    if (operation.armed) {
        operation.armed = false;
        if (operation.storage != nullptr) {
            memory::FastMem::Global().Free(operation.storage,
                                           sizeof(race::WorldIcon), nullptr);
        }
    }
}

void ConstructAndPublishIcon(void* payload) {
    auto& operation = *static_cast<IconConstruction*>(payload);
    operation.storage = static_cast<race::WorldIcon*>(
        memory::FastMem::Global().Allocate(sizeof(race::WorldIcon), nullptr));
    // The original arms allocation cleanup before calling the constructor.
    operation.armed = true;
    if (operation.storage != nullptr) {
        float angle;
        std::memcpy(&angle, &operation.headingBits, sizeof(angle));
        auto* const icon = race::WorldIcon::Construct(operation.storage,
            static_cast<unsigned short>(operation.kind), operation.position, angle);
        operation.result = icon;
        if (icon != nullptr) {
            auto& manager = *operation.manager;
            auto& count = *reinterpret_cast<volatile unsigned*>(&manager.field_2bc);
            const unsigned index = count;
            auto* const icons = reinterpret_cast<race::WorldIcon* volatile*>(
                manager.field_2c4);
            icons[index] = icon;
            // An aliased table store can replace the count itself.
            count = count + 1u;
            if (operation.marked != 0) {
                *reinterpret_cast<unsigned char*>(&icon->flags) |= 0x10u;
            }
        }
    }
    operation.armed = false;
}

}  // namespace

race::WorldIcon* GameplayManager::CreateIcon(unsigned kind,
                                             const unsigned* position,
                                             unsigned headingBits,
                                             unsigned char marked) {
    constexpr unsigned kIconCapacity = 200;
    if (field_2bc >= kIconCapacity) {
        return nullptr;
    }
    IconConstruction operation{this, kind, position, headingBits, marked,
                                nullptr, nullptr, false};
    platform::RunWithRuntimeCleanup(ConstructAndPublishIcon, ReleaseFailedIcon,
                                    &operation);
    return operation.result;
}

bool GameplayManager::IsIconVisible(unsigned value) const {
    const unsigned count = field_2c0;
    if (count == 0) {
        return false;
    }
    void* const* const icons = field_2c4;
    for (unsigned index = 0; index < count; ++index) {
        if (reinterpret_cast<unsigned>(icons[index]) == value) {
            return true;
        }
    }
    return false;
}

void GameplayManager::UnspawnIcons() {
    for (unsigned index = 0; index < field_2bc; ++index) {
        static_cast<race::WorldIcon*>(field_2c4[index])->Unspawn();
    }
}

}  // namespace nfs::attrib
