#include "game/frontend/manager/manager.h"
#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include <new>
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
FEManager* FEManager::Current() {
    return *reinterpret_cast<FEManager* volatile*>(NFS_AT(bss_0091CAE0));
}
void FEManager::EnsureCreated() {
    if (Current() != nullptr) return;
    void* const storage = memory::runtime::Allocate(sizeof(FEManager));
    FEManager* manager = nullptr;
    if (storage != nullptr) {
        manager = ::new (storage) FEManager;
        manager->controllerPromptsBlocked = 0;
        manager->allowControllerPromptsDuringSimulation = 0;
        manager->requestedPackage = nullptr;
        manager->requestArgument = 0;
        manager->requestPlayers = 0xff;
        manager->garageType = 0;
        manager->previousGarageType = 0;
        manager->loadedResource = nullptr;
        manager->unk_24 = 1;
        manager->chyronCountdown = 0;
        manager->secondMusicButtonHeld = 0;
        // Two unaligned word stores in 54ea80; leave padding untouched.
        __builtin_memset(manager->unpluggedControllers, 0, 4);
        __builtin_memset(manager->unpluggedControllers + 4, 0, 4);
    }
    *reinterpret_cast<FEManager**>(NFS_AT(bss_0091CAE0)) = manager;
}

unsigned FEManager::GarageType() const { return ReadGarageType(this); }
unsigned NFS_THISCALL FEManager::ReadGarageType(const FEManager* self) {
    return self->garageType;
}
unsigned FEManager::SetGarageType(unsigned type) {
    const unsigned previous = garageType;
    previousGarageType = previous;
    garageType = type;
    return previous;
}
void FEManager::RequestScreen(const char* package, unsigned argument, unsigned players) {
    requestedPackage = package;
    requestArgument = argument;
    requestPlayers = players;
}
bool FEManager::HasUnpluggedController() const {
    for (unsigned char disconnected : unpluggedControllers) {
        if (disconnected != 0) return true;
    }
    return false;
}
void FEManager::ClearUnpluggedController(FEManager* owner, unsigned index) {
    if (index == 0xffffffffu) return;
    if (index == 4) {
        __builtin_memset(owner->unpluggedControllers, 0, 4);
        __builtin_memset(owner->unpluggedControllers + 4, 0, 4);
    } else {
        // Preserve the original raw index contract, including unsigned wrap.
        *reinterpret_cast<unsigned char*>(reinterpret_cast<unsigned>(owner) + 2u + index) = 0;
    }
}

const char* FEManager::PlatformFile() const {
    switch (garageType) {
        case 1:
            return reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089B580));
        case 2:
            return reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089B558));
        case 3:
            return reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089B52C));
        case 4:
            return reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089B4F8));
        case 5:
            return reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089B4D8));
        default:
            return reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
    }
}

// The platform's short tag, by the same kind of mode passed in. Its table at
// 0x00516EC8 sends three and four to one arm, which is why the two share a
// case here rather than repeating the string.
const char* FEManager::PlatformTag(unsigned mode) {
    switch (mode) {
        case 1:
            return reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089B5BC));
        case 2:
            return reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089B5B4));
        case 3:
        case 4:
            return reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089B5AC));
        case 5:
            return reinterpret_cast<const char*>(NFS_AT_INT(rdata_0089B5A4));
        default:
            return reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
    }
}


}
