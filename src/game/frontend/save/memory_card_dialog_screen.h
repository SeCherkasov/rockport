#pragma once
#include "game/frontend/save/memory_card_keyboard_screen.h"
#include <cstddef>
namespace nfs::frontend {
// The pane owns only the links of each allocated record.
struct __attribute__((may_alias)) CardPaneRecord {
    CardPaneRecord* next;
    CardPaneRecord* previous;
};
static_assert(sizeof(CardPaneRecord) == 8);
static_assert(offsetof(CardPaneRecord, previous) == 4);

// Original four-word row request. Each word remains readable at its native
// post-allocation or post-copy point.
struct MemoryCardRowRequest {
    const char* name;
    const char* caption;
    unsigned tag;
    unsigned flags;
};
static_assert(sizeof(MemoryCardRowRequest) == 0x10);

struct __attribute__((may_alias)) CardSaveRow {
    CardPaneRecord links;
    char name[0x20];
    char caption[0x20];
    unsigned flags;
    unsigned tag;
};
static_assert(sizeof(CardSaveRow) == 0x50);
static_assert(offsetof(CardSaveRow, name) == 8);
static_assert(offsetof(CardSaveRow, caption) == 0x28);
static_assert(offsetof(CardSaveRow, flags) == 0x48);
static_assert(offsetof(CardSaveRow, tag) == 0x4c);

// Shared dialog prefix through +0x84; no separate allocation-size claim.
struct __attribute__((may_alias)) MemoryCardDialogScreen {
    MemoryCardKeyboardScreen keyboard;
    char profileName[0x20];
    unsigned phase;
    unsigned cardState;
    unsigned char dialogVisible;
    unsigned char unk_69[3];
    unsigned unk_6c;
    unsigned buttonMode;
    unsigned char dialogPublished;
    unsigned char awaitingName;
    unsigned char buttonActive;
    unsigned char groupActive;
    unsigned recordList;
    CardPaneRecord paneRecords;
    unsigned char closeMailbox;

    bool AppendSaveRow(MemoryCardRowRequest request);
    void Setup();
    void SetPromptTag(unsigned tag);
    void ShowOK(unsigned message, unsigned flags);
    void ShowOKBorrowed(unsigned message, const volatile unsigned& flags);
    void ShowKeyboard();
    void ShowOverwritePrompt();
    void DismissPendingScreen();
    void ApplyChoiceGroup(unsigned index, unsigned char visible, void* text);
    void ResetChoiceGroups();
    // Compatibility reply of the original entry; no status meaning is assigned.
    unsigned ResetChoiceGroupsOpaque();
    void SetChoiceLines(void* first, void* second, void* third);
    void ApplyDialogMode(void* text, unsigned mode, void* first,
                         void* second, void* third);
    void SetDialogText(void* text);
    void ShowConfirmation(unsigned title, unsigned shape);
    void AskCardError();
    void AskCardBusy();
    void AskDelete();
    void Notify(unsigned message, void* second, unsigned third, unsigned fourth);
    void NotifyBorrowed(volatile unsigned* arguments);
    void TranslateButton(void* message);
    void CompleteExit();
    void StepCardOperation();
    void FinishCardOperation();
    void ClearCardPane();
    void HandlePendingAction(void* payload, unsigned char cancelled);
    void DispatchState(unsigned requestedState);
    void DispatchStateBorrowed(volatile unsigned& requestedState);
private:
    friend struct MemoryCardPromptTagEntries;
    void* SetPromptTagReply(unsigned tag);
    void* RetagPromptRecord(unsigned key, unsigned tag);
    friend struct MemoryCardQuestionEntries;
    int AskCardErrorReply();
    int AskCardBusyReply();
    int AskDeleteReply();
    int FormatProfileQuestion(const char* format);
    friend struct MemoryCardPresentationEntries;
    unsigned SetDialogTextOpaque(void* text);
    unsigned ShowConfirmationBorrowed(unsigned title,
                                      const volatile unsigned& shape);
    unsigned ConfigureConfirmationButtons();
    unsigned PublishConfirmation();
    friend struct MemoryCardChoiceEntries;
    unsigned ApplyChoiceGroupOpaque(unsigned index, unsigned char visible, void* text);
    void* FindChoiceEntry(unsigned index, bool caption);
    unsigned SelectResetChoice(unsigned previousReply);
    void SetChoiceLinesBorrowed(void* const volatile& first,
                                void* const volatile& second,
                                void* const volatile& third);
    void ApplyDialogModeBorrowed(void* const volatile& text,
                                 const volatile unsigned& mode,
                                 void* const volatile& first,
                                 void* const volatile& second,
                                 void* const volatile& third);
    void PublishChoiceSelection(unsigned selection);
    void AnnounceDialogMode();
    friend struct MemoryCardDirectoryEntries;
    bool AppendSaveRowBorrowed(volatile MemoryCardRowRequest& request);
    void PublishCompletedCardMode();
    unsigned PublishCardNotices();
    bool AdvanceCardOperation(unsigned mode, unsigned& busy);
    void CopyCurrentProfileName();
    void PublishAndRestartAutoSave();
    void AnnounceCardCompletion();
    static void BroadcastCardSelection();
    void ConfirmPendingSave(void* profile, bool startCareer);
    void BeginPendingRace();
    void RestorePendingRecord();
    void AnnouncePendingAction(unsigned message, int target);
    static void NotifyPendingPackages();
    void ResolveCardState(unsigned requestedState);
    void ShowOperationPrompt();
    void SaveNamedProfile();
    void AnnounceSaveFailure();
    void InvokeStateAction();
    void PublishDialog();
    void DismissDialog();
    void AcceptProfileName();
    void CancelProfileName();
    static void SettleProfile(void* profile);
    static void PushPendingScreen(unsigned second);
    void ApplyExitDestination(unsigned flags);
    static void PublishProfileAudio();
    static void CompletePendingCallback();
    static void BroadcastCompletion();
    static void ResetPendingMonitor();
};
static_assert(offsetof(MemoryCardDialogScreen, keyboard) == 0);
static_assert(offsetof(MemoryCardDialogScreen, profileName) == 0x40);
static_assert(offsetof(MemoryCardDialogScreen, cardState) == 0x64);
static_assert(offsetof(MemoryCardDialogScreen, dialogVisible) == 0x68);
static_assert(offsetof(MemoryCardDialogScreen, buttonMode) == 0x70);
static_assert(offsetof(MemoryCardDialogScreen, dialogPublished) == 0x74);
static_assert(offsetof(MemoryCardDialogScreen, groupActive) == 0x77);
static_assert(offsetof(MemoryCardDialogScreen, recordList) == 0x78);
static_assert(offsetof(MemoryCardDialogScreen, paneRecords) == 0x7c);
static_assert(offsetof(MemoryCardDialogScreen, closeMailbox) == 0x84);
}  // namespace nfs::frontend
