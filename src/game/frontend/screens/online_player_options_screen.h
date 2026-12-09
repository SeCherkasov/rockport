#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::frontend {

// The class whose vtable is at 0x0089E924, as its methods read it. The
// table is tied to the class: the destructor 0x0054C080 and constructor 0x0055F6E0
// store it (at 0x0054C09D and 0x0055F720); it holds 0x0055F7D0 in its
// slots. The other bodies get `this` passed on from those; each link is
// checked against the original. Offsets are from the bodies at 0x0054C080,
// 0x0054C0F0, 0x0054C570, 0x0054C7E0, 0x005579E0, 0x0055F6E0, 0x0055F7D0;
// the factory selector reserves 0xFC bytes. The words at +0x10, +0x2C are
// read with different types and stay At<> in the bodies.
struct __attribute__((may_alias)) OnlinePlayerOptionsScreen {
    unsigned field_0;
    unsigned char pad_4[0x2c];
    unsigned char field_30;
    unsigned char pad_31[0x13];
    void* field_44;
    unsigned char pad_48[0x8];
    unsigned field_50;
    unsigned char pad_54[0x4];
    void* field_58;
    unsigned char pad_5c[0x4];
    void* field_60;
    unsigned char pad_64[0x7c];
    unsigned char field_e0;
    unsigned char pad_e1[0x7];
    unsigned char field_e8;
    unsigned char pad_e9[0x3];
    unsigned field_ec;
    void* field_f0;
    unsigned char field_f4;
    unsigned char field_f5;
    unsigned char field_f6;
    unsigned char field_f7;
    unsigned char field_f8;
    unsigned char field_f9;
    unsigned char field_fa;

    // Whole native factory562300 and scalar deleting entry5577B0.
    static OnlinePlayerOptionsScreen* __attribute__((naked, noipa)) Create(void* setup);
    static OnlinePlayerOptionsScreen* NFS_THISCALL __attribute__((naked, noipa))
        Delete(OnlinePlayerOptionsScreen* screen, unsigned flags);

    // Original lifecycle entries; the constructor protects its incoming setup home.
    static void* NFS_THISCALL __attribute__((naked, noipa))
        InitializeStorage(void* storage, void* setup);
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        DestroyStorage(void* storage);
    void Destroy();

    // Opaque native EAX, including terminal provider replies.
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) AdvancePending(
        OnlinePlayerOptionsScreen* self);
    static unsigned NFS_THISCALL ShowMessageAction(OnlinePlayerOptionsScreen* self);

    // Rebuilds the existing seven-slot online player option list (0x0054C0F0).
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        RebuildOptionRows(OnlinePlayerOptionsScreen* self);

    // Whole selected-entry action protocol (0x0054C850); opaque native EAX.
    static unsigned NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        ActOnSelectedEntry(OnlinePlayerOptionsScreen* self);

    // Message slot 0x0055F7D0: only key is read; all four homes stay intact.
    static void NFS_THISCALL __attribute__((naked, noipa)) DispatchEvent(
        OnlinePlayerOptionsScreen*, unsigned key, void*, void*, void*);

    // Whole outgoing-request protocols; returns expose only native opaque EAX.
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) SendInvitation(
        OnlinePlayerOptionsScreen*, void* target);
    static unsigned NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        SendPrivateMessage(OnlinePlayerOptionsScreen*);

    // Whole cdecl0 saved-profile refresh; transports the final screen reply.
    static unsigned __attribute__((noipa, force_align_arg_pointer)) RefreshSavedProfile();

    // Native54C620: whole selected-player session request, void thiscall0 RET0.
    static void NFS_THISCALL __attribute__((force_align_arg_pointer))
        RequestPlayerSession(OnlinePlayerOptionsScreen* self);

    // Native53F630: opaque full DWORD, not a semantic status or AL boolean.
    static unsigned NFS_THISCALL __attribute__((force_align_arg_pointer))
        CompletePlayerRequest(OnlinePlayerOptionsScreen*, int first, int second);
    // Native544CA0: cdecl4, forwarding the second/third homes to the method.
    static unsigned __attribute__((force_align_arg_pointer))
        CompletePlayerRequestCallback(void*, void*, void*, OnlinePlayerOptionsScreen*);

    // Two request completions: original thiscall2 RET8, full signed-word
    // replies kept literally; the callback transports those same32 bits.
    static int NFS_THISCALL __attribute__((force_align_arg_pointer))
        CompleteInvitation(OnlinePlayerOptionsScreen*, unsigned first, int code);
    static int NFS_THISCALL __attribute__((force_align_arg_pointer))
        CompletePlayerSession(OnlinePlayerOptionsScreen*, int first, int message);
    static unsigned __attribute__((force_align_arg_pointer))
        CompleteInvitationCallback(void*, void*, void*, OnlinePlayerOptionsScreen*);
    static unsigned __attribute__((force_align_arg_pointer))
        CompletePlayerSessionCallback(void*, void*, void*, OnlinePlayerOptionsScreen*);

    // Native53F850/544CC0: full rawDWORD on success, suppressed-108 and
    // report paths; no semantic status or ALboolean is promised.
    static unsigned NFS_THISCALL __attribute__((force_align_arg_pointer))
        CompleteDialogRequest(OnlinePlayerOptionsScreen*, unsigned first, int code);
    static unsigned __attribute__((force_align_arg_pointer))
        CompleteDialogRequestCallback(void*, void*, void*, OnlinePlayerOptionsScreen*);

    // Native53FA90/540020 and their cdecl4 callbacks: full opaque DWORDs.
    // Confirm's missing package returns1; subsequent missing nodes return0.
    static unsigned NFS_THISCALL __attribute__((force_align_arg_pointer))
        CompletePrivateMessage(OnlinePlayerOptionsScreen*, unsigned first, int message);
    static unsigned NFS_THISCALL __attribute__((force_align_arg_pointer))
        ConfirmEntryRemoval(OnlinePlayerOptionsScreen*, unsigned first, unsigned second);
    static unsigned __attribute__((force_align_arg_pointer))
        CompletePrivateMessageCallback(void*, void*, void*, OnlinePlayerOptionsScreen*);
    static unsigned __attribute__((force_align_arg_pointer))
        ConfirmEntryRemovalCallback(void*, void*, void*, OnlinePlayerOptionsScreen*);

private:
    static unsigned RestartCompletionScript(void* package, unsigned missingPackageReply);
    static void RemoveCompletedInvitationEntry(OnlinePlayerOptionsScreen*);
    static void RetireCompletedPlayerRequests();
    static void PublishPlayerRequestCompletion(OnlinePlayerOptionsScreen*, char* message);
    static void RetirePlayerRequests();
    static void ClearUnavailablePlayerSession(OnlinePlayerOptionsScreen* self);
    struct SavedProfileRefresh;
    static void PublishSavedPlayerEntry(const unsigned char* profile);
    struct Allocation;
    static OnlinePlayerOptionsScreen* __attribute__((noipa, force_align_arg_pointer))
        CreateBody(void* const volatile* setup);
    static void __attribute__((noipa, force_align_arg_pointer)) ConstructAllocation(void*);
    static void __attribute__((noipa, force_align_arg_pointer)) ReleaseAllocation(void*);
    static OnlinePlayerOptionsScreen* __attribute__((noipa, force_align_arg_pointer))
        DeleteBody(OnlinePlayerOptionsScreen*, const volatile unsigned char* flags);
    struct Lifetime;
    static OnlinePlayerOptionsScreen* __attribute__((noipa, force_align_arg_pointer))
        InitializeBody(OnlinePlayerOptionsScreen*, void* setup);
    static void __attribute__((noipa, force_align_arg_pointer)) ConstructLifetime(void*);
    static void __attribute__((noipa, force_align_arg_pointer)) DestroyLifetime(void*);
    static void __attribute__((noipa, force_align_arg_pointer)) ReleaseLifetimeStage(void*);
    static void __attribute__((noipa, force_align_arg_pointer)) UnwindLifetime(void*);
    void InitializeOptionState();
    static unsigned __attribute__((noipa, force_align_arg_pointer))
        SendInvitationBody(OnlinePlayerOptionsScreen*, void* const volatile*);
    unsigned CountOutstandingInvitations();
    unsigned FinishOutgoingRequest(unsigned answer, unsigned sentText,
                                   bool privateMessage);
    static void __attribute__((noipa, force_align_arg_pointer))
        DispatchEventBody(OnlinePlayerOptionsScreen*, unsigned key);
    static void PostEventFallback(void*, unsigned key);
    static void RefreshEventPanel(void*);
    static void ReleaseEventBlock(void*);
    static void SelectEventDefaultChild(void*);
    static void SendEventPrivateOrPost(void*, unsigned kind, unsigned failure);
    static void PostEventVoiceLine(void*);
    static void ScanEventRoster();
    static void RefreshEventRecord(void*);
    static void FinishMessengerEvent(void*);
    static void RefreshSelectedEntry();
    unsigned JoinSelectedEntry();
    unsigned RemoveSelectedEntry();
    unsigned RequestSelectedEntryRemoval();
    unsigned ChallengeSelectedEntry();
    bool BuildOptionCaption(unsigned slot, unsigned key, char* text);
    static void AttachOptionRow(void* list, unsigned slot, char* text);
    void ClearUnusedOptionWidgets(unsigned built);
    void RestoreOptionSelection(void* list, int wanted);
    static void FinishOptionRows(void* list);
    static unsigned __attribute__((noipa, force_align_arg_pointer))
        AdvancePendingBody(OnlinePlayerOptionsScreen* self);
    unsigned WaitForDeadline();
    unsigned CompletePendingAction();
    unsigned ResolveReply();
    unsigned OpenOtherPlayer();
    unsigned ResolveRanking();
    unsigned RaiseRankingOverlay(unsigned key, unsigned slot);
    unsigned OpenFeedback();
};
static_assert(sizeof(OnlinePlayerOptionsScreen) == 0xfc);
static_assert(offsetof(OnlinePlayerOptionsScreen, field_0) == 0x0);
static_assert(offsetof(OnlinePlayerOptionsScreen, field_30) == 0x30);
static_assert(offsetof(OnlinePlayerOptionsScreen, field_44) == 0x44);
static_assert(offsetof(OnlinePlayerOptionsScreen, field_50) == 0x50);
static_assert(offsetof(OnlinePlayerOptionsScreen, field_58) == 0x58);
static_assert(offsetof(OnlinePlayerOptionsScreen, field_60) == 0x60);
static_assert(offsetof(OnlinePlayerOptionsScreen, field_e0) == 0xe0);
static_assert(offsetof(OnlinePlayerOptionsScreen, field_e8) == 0xe8);
static_assert(offsetof(OnlinePlayerOptionsScreen, field_ec) == 0xec);
static_assert(offsetof(OnlinePlayerOptionsScreen, field_f0) == 0xf0);
static_assert(offsetof(OnlinePlayerOptionsScreen, field_f4) == 0xf4);
static_assert(offsetof(OnlinePlayerOptionsScreen, field_f5) == 0xf5);
static_assert(offsetof(OnlinePlayerOptionsScreen, field_f6) == 0xf6);
static_assert(offsetof(OnlinePlayerOptionsScreen, field_f7) == 0xf7);
static_assert(offsetof(OnlinePlayerOptionsScreen, field_f8) == 0xf8);
static_assert(offsetof(OnlinePlayerOptionsScreen, field_f9) == 0xf9);
static_assert(offsetof(OnlinePlayerOptionsScreen, field_fa) == 0xfa);

}  // namespace nfs::frontend
