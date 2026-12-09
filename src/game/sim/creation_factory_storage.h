#pragma once

#include <cstdint>

#include "game/sim/creation_registry.h"

namespace nfs::sim {

struct ExplosionFactoryEntryStorage {
    CreationRegistry::Entry entry;
    std::uint32_t reserved;
};
static_assert(sizeof(ExplosionFactoryEntryStorage) == 0x10);

extern CreationRegistry::Entry aiTrafficManagerFactoryEntry __asm__("aiTrafficManagerFactoryEntry");
extern CreationRegistry::Entry aiRoadBlockFactoryEntry __asm__("aiRoadBlockFactoryEntry");
extern CreationRegistry::Entry gpsFactoryEntry __asm__("gpsFactoryEntry");
extern CreationRegistry::Entry aiPursuitFactoryEntry __asm__("aiPursuitFactoryEntry");
extern CreationRegistry::Entry aiCopManagerFactoryEntry __asm__("aiCopManagerFactoryEntry");
extern CreationRegistry::Entry avoidableManagerFactoryEntry __asm__("avoidableManagerFactoryEntry");
extern CreationRegistry::Entry nisListenerActivityFactoryEntry __asm__("nisListenerActivityFactoryEntry");
extern CreationRegistry::Entry pVehicleFactoryEntry __asm__("pVehicleFactoryEntry");
extern CreationRegistry::Entry smackableFactoryEntry __asm__("smackableFactoryEntry");
extern ExplosionFactoryEntryStorage explosionFactoryEntry __asm__("explosionFactoryEntry");
extern CreationRegistry::Entry onlineGameFactoryEntry __asm__("onlineGameFactoryEntry");
extern CreationRegistry::Entry careerGameFactoryEntry __asm__("careerGameFactoryEntry");
extern CreationRegistry::Entry quickGameFactoryEntry __asm__("quickGameFactoryEntry");
extern CreationRegistry::Entry nisActivityFactoryEntry __asm__("nisActivityFactoryEntry");
extern CreationRegistry::Entry gameplayActivityFactoryEntry __asm__("gameplayActivityFactoryEntry");
extern CreationRegistry::Entry soundAIFactoryEntry __asm__("soundAIFactoryEntry");
extern CreationRegistry::Entry pathFinderFactoryEntry __asm__("pathFinderFactoryEntry");

}  // namespace nfs::sim
