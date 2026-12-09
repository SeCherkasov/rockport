#pragma once
#include "core/original.h"
#include "game/frontend/screens/base_screen.h"
#include "game/frontend/widgets/slider_row_list.h"
#include <cstddef>
namespace nfs::frontend {
struct RideInfo;
struct __attribute__((may_alias)) OnlineGameRoomScreen {
    BaseScreen base;
    union { unsigned unk_2c; int statusDeadline; };
    SliderRowList rows;
    // Borrowed chat-panel storage; its implementation and table remain unchanged.
    unsigned char chatState[0x1080];
    void* chatInput;
    void* dialog;
    unsigned pendingDialog;
    RideInfo* previewRide;
    unsigned profileRecordValue;
    unsigned unk_1178;
    unsigned char childScreenOpen, refreshAfterChild, unk_117e[2];
    int deadline;
    unsigned char deadlineArmed, wideChat, unk_1186[2];
    void* rememberedSelection;
    unsigned char localSessionFlag, unk_118d[7];
    union { unsigned pendingReadyCheck; struct { unsigned char readyByte, unk_1195[3]; }; };
    unsigned selectionIndex;
    unsigned char carSelectionOpen, unk_119d, selectedOwnName, unk_119f;
    unsigned char unk_11a0, settingsDirty, unk_11a2, closing;
    union { unsigned char unk_11a4; unsigned char hasForcedReady; };
    union { unsigned char unk_11a5; unsigned char countdownComplete; };
    unsigned char roomNameChanged, peerLeft;
    unsigned char carRequestPending, unk_11a9[3];
    union { unsigned unk_11ac; struct { unsigned char launchErrorPending, unk_11ad[3]; }; };
    union {
        struct { unsigned unk_11b0, unk_11b4, unk_11b8, unk_11bc; };
        struct { unsigned button; int first, second; unsigned text; } launchError;
    };

    // The native constructor reuses its original setup word during package lookup.
    OnlineGameRoomScreen* Initialize(void* volatile& setup);
    void Destroy();
    OnlineGameRoomScreen* Delete(const volatile unsigned& flags);
    static OnlineGameRoomScreen* Create(void* const volatile& setup);
    void Notify(unsigned message, void* second, unsigned third, unsigned fourth);
    void RebuildStatusRows();
    void RebuildReadyRows();
    void PublishSettings();
    static void PublishRaceDetails(OnlineGameRoomScreen* screen);
    void RefreshReadyState();
    void RefreshPingRows();
    static void NFS_THISCALL ShowModeratePing(OnlineGameRoomScreen* screen, unsigned row);
    static void NFS_THISCALL ShowPoorPing(OnlineGameRoomScreen* screen, unsigned row);
    void AnnounceRoomName();
    void RememberParticipantName(const char* text);
    void FlushParticipantNames();
    void ResumeLobby();
    static void NFS_THISCALL CompleteClosing(OnlineGameRoomScreen* screen);
    // Cdecl callback: unused response word and borrowed screen context.
    static void HandleCarSelectionResult(void*, OnlineGameRoomScreen* screen);
    void UpdateSelectionLabel();
    void RequestLeave();
    void RebuildMemberRows();
    static void NFS_THISCALL AppendReadyRow(OnlineGameRoomScreen*, int index);
    void StartRace();
    void RefreshRaceCountdown();
    // Cdecl callback: response record and borrowed screen context.
    static void HandleRoomCreationResult(void* record, void* screen);
    static unsigned HandleLaunchResult(volatile unsigned* arguments);
    static void HandleLeaveEvent(volatile unsigned* arguments);
    static void HandleSessionEvent(volatile unsigned* code);
private:
    struct Construction;
    struct Allocation;
    static void ConstructBody(void*);
    static void DestroyBody(void*);
    static void ReleaseRows(void*);
    static void ReleaseBase(void*);
    static void ReleaseConstruction(void*);
    static void AllocateBody(void*);
    static void ReleaseAllocation(void*);
    void ReleaseServices();
    void InviteLaunchParticipants();
    void PublishLaunchFailure(unsigned textHash);
    void PublishRoomCreationFailure(unsigned responseKey);
    void ArmLaunchDeadline();
    void EnsureCountdownState(unsigned state);
    void BroadcastCountdownChanged();
    void* FindReadyIndicator(const char* heldName, unsigned key);
    void ClearReadyIndicator(unsigned widget, unsigned entry);
    void PublishReadyMessage(unsigned message);
    void RefreshReadyMessage(void* localSession, void* roomSession);
    void ClearPingRow(unsigned row);
    void ShowNamedPingRow(unsigned row);
    void ShowMeasuredPingRow(void* sessions, unsigned index, unsigned row);
    void InitializeRoomRecords(void* volatile* scratch);
    void ConnectRoomServices(void* volatile* scratch);
    void RelayoutAndNotify();
    void SelectThree(unsigned childKey);
    void RoomNameChanged();
    void Poll();
    void Tick();
    void PickCar();
    void AskToLeave(int mode);
    void LeaveRoom();
    void SayReady();
    void StageTwo(unsigned message, void* second, int mode);
};
static_assert(offsetof(OnlineGameRoomScreen, countdownComplete) == 0x11a5);
static_assert(offsetof(OnlineGameRoomScreen, launchErrorPending) == 0x11ac);
static_assert(offsetof(OnlineGameRoomScreen, launchError) == 0x11b0);
static_assert(sizeof(OnlineGameRoomScreen) == 0x11c0);
static_assert(offsetof(OnlineGameRoomScreen, statusDeadline) == 0x2c);
static_assert(offsetof(OnlineGameRoomScreen, hasForcedReady) == 0x11a4);
static_assert(offsetof(OnlineGameRoomScreen, rows) == 0x30);
static_assert(offsetof(OnlineGameRoomScreen, chatState) == 0xe4);
static_assert(offsetof(OnlineGameRoomScreen, chatInput) == 0x1164);
static_assert(offsetof(OnlineGameRoomScreen, dialog) == 0x1168);
static_assert(offsetof(OnlineGameRoomScreen, previewRide) == 0x1170);
static_assert(offsetof(OnlineGameRoomScreen, childScreenOpen) == 0x117c);
static_assert(offsetof(OnlineGameRoomScreen, deadline) == 0x1180);
static_assert(offsetof(OnlineGameRoomScreen, rememberedSelection) == 0x1188);
static_assert(offsetof(OnlineGameRoomScreen, pendingReadyCheck) == 0x1194);
static_assert(offsetof(OnlineGameRoomScreen, selectionIndex) == 0x1198);
static_assert(offsetof(OnlineGameRoomScreen, carSelectionOpen) == 0x119c);
static_assert(offsetof(OnlineGameRoomScreen, unk_119d) == 0x119d);
static_assert(offsetof(OnlineGameRoomScreen, settingsDirty) == 0x11a1);
static_assert(offsetof(OnlineGameRoomScreen, closing) == 0x11a3);
static_assert(offsetof(OnlineGameRoomScreen, carRequestPending) == 0x11a8);
namespace game_room_entries {
void SessionCallback(int, void*, void*);
void LeaveCallback(void*, void*);
unsigned LaunchCallback(void*, void*);
}
} // namespace nfs::frontend
