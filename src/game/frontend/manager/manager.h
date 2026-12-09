#pragma once
#include <cstddef>

#include "core/original.h"

namespace nfs::frontend {
// Shared front-end state. The allocation is 0x30 bytes (InitOnline, 54ea80).
struct FEManager {
    static FEManager* Current();
    static void EnsureCreated();
    void Update();
    void ReleaseInput();
    void CompleteLoad();
    unsigned SetGarageType(unsigned type);
    unsigned GarageType() const;
    static unsigned NFS_THISCALL ReadGarageType(const FEManager*);
    const char* PlatformFile() const;
    static const char* PlatformTag(unsigned type);
    bool HasUnpluggedController() const;
    static void ClearUnpluggedController(FEManager* owner, unsigned index);
    static void MarkMissingController(FEManager* owner, int index);
    static void RefreshMusicButton();
    void RequestScreen(const char* package, unsigned argument, unsigned players);

    unsigned char controllerPromptsBlocked;
    unsigned char allowControllerPromptsDuringSimulation;
    unsigned char unpluggedControllers[8];
    unsigned char unk_0a[2];
    const char* requestedPackage;
    unsigned requestArgument;
    unsigned requestPlayers;
    unsigned garageType;
    unsigned previousGarageType;
    void* loadedResource;
    unsigned char unk_24;
    unsigned char unk_25[3];
    int chyronCountdown;
    unsigned char secondMusicButtonHeld;
    unsigned char unk_2d[3];

private:
    void ResumeStartup();
    void PublishGarageRide();
    void PrepareGarageReturn();
    void ResetInputAfterLoad();
    void OpenRequestedScreen();
    void ServiceInput();
    void CheckControllerConnections();
    bool AdvanceScreens();
    void FinishFrame();
};
static_assert(sizeof(FEManager) == 0x30);
static_assert(offsetof(FEManager, controllerPromptsBlocked) == 0);
static_assert(offsetof(FEManager, allowControllerPromptsDuringSimulation) == 1);
static_assert(offsetof(FEManager, unpluggedControllers) == 2);
static_assert(offsetof(FEManager, requestedPackage) == 0xc);
static_assert(offsetof(FEManager, requestArgument) == 0x10);
static_assert(offsetof(FEManager, requestPlayers) == 0x14);
static_assert(offsetof(FEManager, garageType) == 0x18);
static_assert(offsetof(FEManager, previousGarageType) == 0x1c);
static_assert(offsetof(FEManager, loadedResource) == 0x20);
static_assert(offsetof(FEManager, chyronCountdown) == 0x28);
static_assert(offsetof(FEManager, secondMusicButtonHeld) == 0x2c);
}
