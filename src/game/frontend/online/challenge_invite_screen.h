#pragma once
#include "game/frontend/screens/base_screen.h"
namespace nfs::frontend {
struct __attribute__((may_alias)) OnlineChallengeInviteScreen {
    BaseScreen base;
    void* dialog;
    unsigned char leaving;
    unsigned char unk_31[3];
    unsigned unk_34;
    unsigned unk_38;
    int raceType;
    unsigned ranked;
    unsigned playerCount;
    unsigned nitrous;
    unsigned collision;
    unsigned traffic;
    unsigned laps;
    unsigned eventHash;
    unsigned reversed;
    unsigned char unk_60[0xc0];
    char sessionDescription[0x20];
    unsigned privateRace;
    unsigned unk_144;
    void* invitation;
    unsigned char offered;
    unsigned char tearingDown;
    unsigned char awaitingSummary;
    unsigned char roomAlreadyOpen;

    OnlineChallengeInviteScreen* Initialize(void* setup);
    void Destroy();
    OnlineChallengeInviteScreen* Delete(const volatile unsigned& flags);
    static OnlineChallengeInviteScreen* Create(void* const volatile& setup);
    void HandleMessage(unsigned message, unsigned payload, unsigned second, unsigned third);
    void Refill();
    void PublishSummary();
    void LoadSummary();
private:
    struct Lifetime;
    struct Allocation;
    static void ConstructBody(void*);
    static void DestroyBody(void*);
    static void ReleaseBase(void*);
    static void AllocateBody(void*);
    static void ReleaseAllocation(void*);
    void InitializeTitle();
    int ReadSessionNumber(const char* key, int fallback);
    void ConfirmLeave();
    void LeaveSession(unsigned kind);
    void ChooseJoinOrOffer();
    void SelectInvitationActions();
    void ReceiveSessionUpdate();
    void FocusRoomAction();
    void ShowPendingInvitation();
    void PostLeave();
    void FinishIfEmpty();
};
static_assert(sizeof(OnlineChallengeInviteScreen) == 0x150);
static_assert(offsetof(OnlineChallengeInviteScreen, dialog) == 0x2c);
static_assert(offsetof(OnlineChallengeInviteScreen, leaving) == 0x30);
static_assert(offsetof(OnlineChallengeInviteScreen, raceType) == 0x3c);
static_assert(offsetof(OnlineChallengeInviteScreen, eventHash) == 0x58);
static_assert(offsetof(OnlineChallengeInviteScreen, sessionDescription) == 0x120);
static_assert(offsetof(OnlineChallengeInviteScreen, privateRace) == 0x140);
static_assert(offsetof(OnlineChallengeInviteScreen, invitation) == 0x148);
static_assert(offsetof(OnlineChallengeInviteScreen, roomAlreadyOpen) == 0x14f);
} // namespace nfs::frontend
