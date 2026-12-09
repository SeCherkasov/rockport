#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {

// Native 54E6D0 and factory559030 establish the complete 0x3c-byte screen.
struct NetWaitScreen final {
    unsigned char reserved00[0x10];
    const char* package;
    unsigned char reserved14[0x1c];
    void* waitDialog;
    int deadlineTicks;
    unsigned char closed;

    NetWaitScreen* Initialize(void* setup);
    void Destroy();
    NetWaitScreen* Delete(const volatile unsigned& flags);
    static NetWaitScreen* Create(void* const volatile& setup);
    void RefreshPage();

    static void NFS_THISCALL Notify(NetWaitScreen* screen, unsigned message,
                                    unsigned second, unsigned third, unsigned fourth);

private:
    struct Construction;
    struct Allocation;
    static void ConstructBody(void*);
    static void ReleaseBase(void*);
    static void AllocateBody(void*);
    static void ReleaseAllocation(void*);
    void ClearAddressEntry();
    void PublishInitialNames();
    void Enter();
    void Tick();
    void CaptureConnectionNames();
    void ArmDeadline();
    void FinishWaiting();
    static void PopScreen();
};

static_assert(offsetof(NetWaitScreen, package) == 0x10);
static_assert(offsetof(NetWaitScreen, waitDialog) == 0x30);
static_assert(offsetof(NetWaitScreen, deadlineTicks) == 0x34);
static_assert(offsetof(NetWaitScreen, closed) == 0x38);

static_assert(sizeof(NetWaitScreen) == 0x3c);

} // namespace nfs::frontend
