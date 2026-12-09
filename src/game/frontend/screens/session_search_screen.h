#pragma once

#include "core/original.h"
#include "game/frontend/screens/base_screen.h"

namespace nfs::frontend {

// Native factory 0x55bf70 owns 0x48 bytes; table 0x89c9ec has three slots.
// The shared third slot and the internals of the network request remain borrowed.
struct __attribute__((may_alias)) SessionSearchScreen {
    BaseScreen base;
    unsigned char volatile advanced, creatingSession, searchSent, searchFailed;
    unsigned volatile deadline;
    unsigned char volatile unk_34, unk_35, choiceReady;
    unsigned char unk_37;
    int volatile resultCount;
    void* volatile dialog;
    unsigned volatile mode;
    int volatile retryResult;

    static SessionSearchScreen* __attribute__((naked, noipa)) NFS_THISCALL
    Initialize(SessionSearchScreen* screen, void* setup, const unsigned* modeSource);
    static void NFS_THISCALL Destroy(SessionSearchScreen* screen);
    static SessionSearchScreen* __attribute__((naked, noipa)) NFS_THISCALL
    Delete(SessionSearchScreen* screen, unsigned flags);
    static SessionSearchScreen* __attribute__((naked, noipa))
    Create(void* setup, const unsigned* modeSource);
    static void NFS_THISCALL CreateSession(SessionSearchScreen* screen);
    static void NFS_THISCALL StartSearch(SessionSearchScreen* screen);
    static void __attribute__((naked, noipa)) NFS_THISCALL
    Notify(SessionSearchScreen* screen, unsigned message, unsigned second,
           unsigned third, unsigned fourth);

private:
    enum class DialogChoice : unsigned {
        ReturnToMain = 1,
        CreateSession = 2,
        SearchAgain = 3
    };
    struct Lifetime;
    struct Creation;
    static void ConstructStorage(void* payload);
    static void DestroyStorage(void* payload);
    static void ReleaseLifetime(void* payload);
    static SessionSearchScreen* ConstructArguments(SessionSearchScreen* screen,
                                                    const volatile unsigned* args);
    static SessionSearchScreen* DeleteArguments(SessionSearchScreen* screen,
                                                 const volatile unsigned char* flags);
    static void CreateStorage(void* payload);
    static void ReleaseCreation(void* payload);
    static SessionSearchScreen* CreateArguments(const volatile unsigned* args);
    static void Route(SessionSearchScreen* screen, unsigned message);
    static void Tick(SessionSearchScreen* screen);
    static bool TryAdvanceToResults(SessionSearchScreen* screen);
    static void ShowTimeoutIfDue(SessionSearchScreen* screen);
    static void HandleSearchAgain(SessionSearchScreen* screen);
    static void HandleRetryResult(SessionSearchScreen* screen);
};
static_assert(sizeof(SessionSearchScreen) == 0x48);
static_assert(offsetof(SessionSearchScreen, advanced) == 0x2c);
static_assert(offsetof(SessionSearchScreen, deadline) == 0x30);
static_assert(offsetof(SessionSearchScreen, unk_34) == 0x34);
static_assert(offsetof(SessionSearchScreen, resultCount) == 0x38);
static_assert(offsetof(SessionSearchScreen, dialog) == 0x3c);
static_assert(offsetof(SessionSearchScreen, mode) == 0x40);
static_assert(offsetof(SessionSearchScreen, retryResult) == 0x44);

}  // namespace nfs::frontend
