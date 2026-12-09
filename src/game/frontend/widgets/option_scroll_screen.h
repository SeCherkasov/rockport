#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/frontend/screens/base_screen.h"
#include "game/frontend/widgets/slider_row_list.h"
#include "game/frontend/widgets/fe_scroll_bar.h"

namespace nfs::frontend {

struct OptionSessionRecord;
struct OptionSessionDatum;

// The class whose vtable is at 0x0089DCB0 (constructors 0x00535D20,
// 0x005615F0), as its methods read it. Offsets are from the body at
// 0x0055BFD0; the size is not known (no allocation site read).
// Further offsets are from the bodies at 0x005220C0, 0x00522280, 0x00522470,
// 0x0054AB00, 0x0054ABA0, 0x00554D70, 0x00554DF0, 0x005615F0.
struct __attribute__((may_alias)) OptionScrollScreen {
    union {
        BaseScreen base;
        struct {
            unsigned field_0;
            unsigned char pad_4[8];
            unsigned char field_c;
            unsigned char pad_d[3];
            void* field_10;
            unsigned char pad_14[0x18];
        };
    };
    union {
        SliderRowList scrollRegion;
        struct {
            unsigned char pad_2c[0x24];
            void* field_50;
            unsigned char* field_54;
            void* field_58;
            unsigned char pad_5c[0x78];
            unsigned field_d4;
            unsigned char field_d8;
            unsigned char pad_d9[7];
        };
    };
    SliderRowList optionButtons;
    unsigned char field_194;
    unsigned char field_195;
    unsigned char pad_196[0x2];
    unsigned field_198;
    void* field_19c;
    void* field_1a0;
    unsigned field_1a4;
    unsigned char field_1a8;
    unsigned char field_1a9;
    unsigned char field_1aa;
    unsigned char field_1ab;
    union { unsigned char transientFlag; unsigned char pad_1ac[4]; };
    unsigned counters[1];
    unsigned field_1b4;
    unsigned field_1b8;
    unsigned field_1bc;
    unsigned field_1c0;
    unsigned char field_1c4;
    union { unsigned char availabilityTail[4]; unsigned char pad_1c5[4]; };
    unsigned char unk_1c9[3];
    void* smallButton0;
    void* field_1d0;
    void* field_1d4;
    void* field_1d8;
    void* field_1dc;
    void* field_1e0;
    void* field_1e4;
    void* field_1e8;
    void* field_1ec;
    unsigned char pad_1f0[0x4];
    void* field_1f4;
    void* field_1f8;
    FEScrollBar scrollbar;
    unsigned char field_258;
    unsigned char pad_259[0x3];
    unsigned field_25c;
    unsigned char field_260;
    unsigned char pad_261[0x3];
    unsigned field_264;
    unsigned field_268;

    void Initialize(void* setup);
    void Refill();
    void RefreshSessionRows();
    static void NFS_THISCALL ShowModeratePing(OptionScrollScreen* screen, unsigned row);
    static void NFS_THISCALL ShowPoorPing(OptionScrollScreen* screen, unsigned row);
    void PublishSessionDetails();
    void JoinSelectedSession();
    static void NFS_THISCALL RefreshSessionJoinPrompt(OptionScrollScreen* screen);
    static void NFS_THISCALL PublishSessionJoinPrompt(OptionScrollScreen* screen);
    static void NFS_THISCALL AnnounceSessionNotice(OptionScrollScreen* screen);
    static void NFS_THISCALL WithdrawSessionNotice(OptionScrollScreen* screen);
    static void NFS_THISCALL SyncSessionSelection(OptionScrollScreen* screen, void* wanted)
        __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL PollSessionTotals(OptionScrollScreen* screen)
        __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL PollSessionTimeout(OptionScrollScreen* screen)
        __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL UpdateSessionFilters(OptionScrollScreen* screen)
        __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL PublishSessionPosition(OptionScrollScreen* screen)
        __attribute__((force_align_arg_pointer));
    static int NFS_THISCALL StartSessionSearch(OptionScrollScreen* screen)
        __attribute__((force_align_arg_pointer));
    void ApplySelectedMode();
    void RetargetPane();
    // Native 0x55BFD0: message, raw first pointer, two unread DWORDs; RET 0x10.
    static void NFS_THISCALL __attribute__((force_align_arg_pointer)) HandleSessionMessage(
        OptionScrollScreen* screen, unsigned message, void* first,
        unsigned second, unsigned third);
private:
    void CancelSessionRequest();
    void CompleteSessionJoin();
    void RefreshSessionResponse();
    void* SelectPaneTarget();
    static void DeactivatePreviousPane(void* previous);
    void ActivateCurrentPane();
    void HandoffCurrentPane();
    unsigned BeginModePublication();
    void PublishModeState(unsigned mode);
    static void QueueModeRefresh();
    struct Construction;
    struct SelectedSession;
    bool ResolveSessionForPrompt(void*& session);
    void QueueUnavailableSessionPrompt();
    void CaptureSessionPromptMode(void* session);
    bool HasSessionPromptSelection();
    void* ShowSessionJoinPrompt();
    static void PostSessionJoin(void* target);
    void* ResolveSessionForJoin();
    void AskSessionPing(unsigned message);
    bool ConfirmSessionPing(void* entry);
    bool PromptForSessionPassword(void* entry, const char*& password);
    void StoreSessionPassword(const char* password);
    int RequestSessionJoin(void* entry);
    void ShowSessionJoinFailure();
    void PublishSessionJoinPending(void* entry);
    void* ResolveSelectedSession();
    void PublishSessionIdentity(const SelectedSession& selected);
    void PublishSessionDistance(const SelectedSession& selected);
    void PublishSessionLaps(const SelectedSession& selected);
    void PublishSessionFlags(const SelectedSession& selected);
    void RefreshSessionRow(OptionSessionDatum* datum, int row);
    static void Construct(void* payload);
    static void ReleaseStage(void* payload);
    static void Unwind(void* payload);
    void InitializeState();
    void ConnectSettings();
    void BindWidgets();
    void FinishConstruction();
    void SaveSelectedName(char* name);
    int AppendSessionRows();
    void AppendSessionRow(void* source, OptionSessionRecord* record);
    void PadSessionRows(int count);
    void RestoreSessionSelection(const char* name, int count);
    void FinishRefill(int count);
    void* FindWidget(unsigned key);
    void* FindWidget(const char* name);
};

static_assert(offsetof(OptionScrollScreen, field_0) == 0x0);
static_assert(offsetof(OptionScrollScreen, field_c) == 0xc);
static_assert(offsetof(OptionScrollScreen, field_10) == 0x10);
static_assert(offsetof(OptionScrollScreen, field_50) == 0x50);
static_assert(offsetof(OptionScrollScreen, field_54) == 0x54);
static_assert(offsetof(OptionScrollScreen, field_58) == 0x58);
static_assert(offsetof(OptionScrollScreen, field_d4) == 0xd4);
static_assert(offsetof(OptionScrollScreen, field_d8) == 0xd8);
static_assert(offsetof(OptionScrollScreen, field_194) == 0x194);
static_assert(offsetof(OptionScrollScreen, field_195) == 0x195);
static_assert(offsetof(OptionScrollScreen, field_198) == 0x198);
static_assert(offsetof(OptionScrollScreen, field_19c) == 0x19c);
static_assert(offsetof(OptionScrollScreen, field_1a0) == 0x1a0);
static_assert(offsetof(OptionScrollScreen, field_1a4) == 0x1a4);
static_assert(offsetof(OptionScrollScreen, field_1a8) == 0x1a8);
static_assert(offsetof(OptionScrollScreen, field_1a9) == 0x1a9);
static_assert(offsetof(OptionScrollScreen, field_1aa) == 0x1aa);
static_assert(offsetof(OptionScrollScreen, field_1ab) == 0x1ab);
static_assert(offsetof(OptionScrollScreen, field_1b4) == 0x1b4);
static_assert(offsetof(OptionScrollScreen, field_1b8) == 0x1b8);
static_assert(offsetof(OptionScrollScreen, field_1bc) == 0x1bc);
static_assert(offsetof(OptionScrollScreen, field_1c0) == 0x1c0);
static_assert(offsetof(OptionScrollScreen, field_1c4) == 0x1c4);
static_assert(offsetof(OptionScrollScreen, field_1d0) == 0x1d0);
static_assert(offsetof(OptionScrollScreen, field_1d4) == 0x1d4);
static_assert(offsetof(OptionScrollScreen, field_1d8) == 0x1d8);
static_assert(offsetof(OptionScrollScreen, field_1dc) == 0x1dc);
static_assert(offsetof(OptionScrollScreen, field_1e0) == 0x1e0);
static_assert(offsetof(OptionScrollScreen, field_1e4) == 0x1e4);
static_assert(offsetof(OptionScrollScreen, field_1e8) == 0x1e8);
static_assert(offsetof(OptionScrollScreen, field_1ec) == 0x1ec);
static_assert(offsetof(OptionScrollScreen, field_1f4) == 0x1f4);
static_assert(offsetof(OptionScrollScreen, field_1f8) == 0x1f8);
static_assert(offsetof(OptionScrollScreen, field_258) == 0x258);
static_assert(offsetof(OptionScrollScreen, field_25c) == 0x25c);
static_assert(offsetof(OptionScrollScreen, field_260) == 0x260);
static_assert(offsetof(OptionScrollScreen, field_264) == 0x264);
static_assert(offsetof(OptionScrollScreen, field_268) == 0x268);

static_assert(sizeof(OptionScrollScreen) == 0x26c);
static_assert(offsetof(OptionScrollScreen, base) == 0);
static_assert(offsetof(OptionScrollScreen, scrollRegion) == 0x2c);
static_assert(offsetof(OptionScrollScreen, optionButtons) == 0xe0);
static_assert(offsetof(OptionScrollScreen, transientFlag) == 0x1ac);
static_assert(offsetof(OptionScrollScreen, counters) == 0x1b0);
static_assert(offsetof(OptionScrollScreen, smallButton0) == 0x1cc);
static_assert(offsetof(OptionScrollScreen, scrollbar) == 0x1fc);
}  // namespace nfs::frontend
