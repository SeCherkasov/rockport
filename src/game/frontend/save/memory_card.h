#pragma once

#include <cstddef>

namespace nfs::save {
struct StorageFileRecord;
}

namespace nfs::frontend {

// The original four-word header callback packet. Its second and third words
// remain writable scratch through CheckSaveFolder (0x00559B39).
struct MemoryCardHeaderCompletion {
    void* stream;
    unsigned scratch;
    unsigned flags;
    unsigned unused;
};
static_assert(sizeof(MemoryCardHeaderCompletion) == 0x10);
static_assert(offsetof(MemoryCardHeaderCompletion, scratch) == 0x4);
static_assert(offsetof(MemoryCardHeaderCompletion, flags) == 0x8);

// Five original callback words. The two output-pointer words are read late,
// and may alias each other or this same packet.
struct MemoryCardBufferQuery {
    void* name;
    void* kind;
    void* token;
    void** bufferSize;
    void** buffer;
};
static_assert(sizeof(MemoryCardBufferQuery) == 0x14);
static_assert(offsetof(MemoryCardBufferQuery, bufferSize) == 0xc);
static_assert(offsetof(MemoryCardBufferQuery, buffer) == 0x10);

// MemoryCard, as its methods read it. Offsets are from the bodies at
// 0x005188F0, 0x005189F0, 0x00518AC0, 0x00518C50, 0x00518DF0, 0x005268B0, 0x00526A20,
// 0x00562AB0, 0x00562B80, 0x00563CB0; the size is not known.
// Legacy save detection/status is witnessed at 0x005268A0, 0x00518B40 and 0x00518570.
// State queries/context/flags: 0x00518090, 0x005180B0, 0x005180F0,
// 0x00518120, 0x00518FD0 and 0x00518710.
// Request initialization/reset is witnessed at 0x00518440, 0x00518100 and 0x005637E0.
// The field at +0x2B is from the body at 0x005184D0.
// Load completion and slot ownership: 0x00526C90.
// Asynchronous completion callbacks: 0x00526AC0, 0x00526F60 and 0x00559AC0.
struct MemoryCard {
    const char* field_00;
    unsigned field_04;
    void* field_08;
    unsigned field_0c;
    unsigned char pad_10[0x4];
    unsigned char field_14;
    unsigned char field_15;
    unsigned char field_16;
    unsigned char field_17;
    unsigned char pad_18;
    unsigned char field_19;
    unsigned char field_1a;
    unsigned char field_1b;
    unsigned char ownsUnderground2;
    unsigned char legacyScanPending;
    unsigned char field_1e;
    unsigned char field_1f;
    unsigned char field_20;
    unsigned char field_21;
    unsigned char field_22;
    unsigned char field_23;
    unsigned char field_24;
    unsigned char field_25;
    unsigned char pad_26;
    unsigned char field_27;
    unsigned char pad_28;
    unsigned char field_29;
    unsigned char field_2a;
    unsigned char field_2b;
    unsigned char field_2c;
    unsigned char field_2d;
    unsigned char field_2e;
    unsigned char field_2f;
    unsigned char pad_30[0x8];
    unsigned field_38;
    const char* field_3c;
    unsigned field_40;
    void* field_44;
    unsigned short field_48;
    unsigned short field_4a;
    unsigned field_4c;
    unsigned field_50;
    unsigned field_54;
    int field_58;
    char field_5c;
    unsigned char pad_5d[0x5f];
    unsigned field_bc;
    unsigned field_c0;
    unsigned char pad_c4[0x4];
    void* field_c8;
    void* field_cc;
    void* field_d0;

    static void ReplayDirectoryRecord(save::StorageFileRecord& record);
    static void ReceiveDirectoryRecord(save::StorageFileRecord* record);

    static void CompleteLoad(char* name);

    static void ReportIdleState();
    static void ReportPairReceived();
    static int AcknowledgeRecord();
    static void ReportStatusNotification();
    static unsigned DecodeRequestValue(unsigned value);
    static int ResolveSaveBuffer(MemoryCardBufferQuery incoming);
    static void OpenSaveSelection(void* choice, void* mode);

    static void CompleteAutoSave(unsigned first, unsigned second, unsigned third);
    void FinishSaveSession();

    static void HandleStorageMessage(void* source, void* message);
    void ResetStorageMonitor(unsigned char monitor);
    static unsigned ReplayStorageEvent();

    // The direct event dispatcher discards the native callbacks' opaque EAX.
    static void CompleteDeletedSave(char* name);
    static void CompleteRecordList(void* stream);
    void ContinueAfterRecordList();
    void HandleAutoSaveFailure();

    static void CompleteSave(unsigned which);
    static void CompleteModeChange(void* first, void* second);
    static void CompleteHeader(MemoryCardHeaderCompletion incoming);

    static bool IsIdle();
    static unsigned ResultCode();
    static unsigned char StatusByte();
    static void* PendingContext();
    static void ConfigureRequest(unsigned contextWord, const char* name,
                                 void* buffer, unsigned size);
    void EnableSaveFlags();

    void BeginLegacySaveScan();
    void DetectLegacySaveFiles();
    void PublishLegacySaveStatus();
    void PrepareStorageRequest();
    void ResetOperation(unsigned operation);
    static void ResetPendingMonitor();

    unsigned char IsSaveAllowed(unsigned char forced);
    void ClearSaveFlags();
    void Save(const char* name);
    void Load(const char* name);
    void Delete(const char* name);
    void List(const char* name, void* entries);
    void BeginRun(unsigned char changeMode);
    void ProcessQueuedOperation();
    void ShowAutoSaveIcon();
    void FinishAutoSaveIcon();
    bool IsAutoSaveIconVisible();
    void StartSave();
    void StartAutoSave(unsigned forced);

private:
    friend struct MemoryCardDirectoryEntries;
    static unsigned ReplayDirectoryRecordReply(save::StorageFileRecord& record);
    static unsigned ReceiveDirectoryRecordBorrowed(
        save::StorageFileRecord* const volatile& record);
    static void AppendDirectoryRecord(volatile MemoryCard* card,
                                      save::StorageFileRecord& record);
    static void CopyDirectoryName(volatile MemoryCard* card,
                                  save::StorageFileRecord& record);
    static unsigned CountDirectoryRecord();

    friend struct MemoryCardLoadEntries;
    static unsigned CompleteLoadBorrowed(char* const volatile& name);
    static void TraceLoadData();
    static void ReleaseLoadBuffer();
    static unsigned AcceptLoadedProfile();
    static unsigned RejectLoadedProfile(bool resetStorage);
    static unsigned FinishLoadedProfile();

    friend struct MemoryCardCallbackEntries;
    static void RecordCallback(unsigned tag);
    static unsigned DecodeRequestValueBorrowed(const volatile unsigned& value);
    static int ResolveSaveBufferBorrowed(volatile MemoryCardBufferQuery& incoming);
    static void OpenSaveSelectionBorrowed(
        void* const volatile& choice, void* const volatile& mode);
    static unsigned ChooseSaveSelectionAnnouncement(
        unsigned choice, unsigned mode, void* const volatile& originalChoice);

    friend struct MemoryCardSaveSessionEntries;
    static void CompleteAutoSaveBorrowed(
        const volatile unsigned& first, const volatile unsigned& second,
        volatile unsigned& third);
    static void AnnounceSaveDeviceChange(volatile MemoryCard* card);
    static unsigned SelectSaveSessionAnnouncement(unsigned mode, unsigned flag);
    static bool BroadcastSaveSessionAnnouncement(unsigned key);
    static void FinishSaveSessionResult(unsigned flag, unsigned key,
                                        volatile unsigned& incomingFlag);

    friend struct MemoryCardMonitorEntries;
    static void HandleStorageMessageBorrowed(void* source, void* const volatile& message);
    void ResetStorageMonitorBorrowed(const volatile unsigned char& monitor);
    static void PublishStorageMessageKind(void* message, volatile MemoryCard* card);
    static void HandleBusyStorageMessage(void* message, volatile MemoryCard* card);
    static void PublishStorageMessage(void* message, volatile MemoryCard* card);

    friend struct MemoryCardListEntries;
    static unsigned CompleteDeletedSaveBorrowed(char* const volatile& name);
    static unsigned CompleteRecordListBorrowed(void* const volatile& stream);
    unsigned ContinueAfterRecordListReply();
    unsigned HandleAutoSaveFailureReply();
    unsigned ContinueCardOperation(bool autoSave);
    static void ResetDeletedProfile(char* name);

    friend struct MemoryCardCompletionEntries;
    static unsigned CompleteSaveBorrowed(volatile unsigned& which);
    static unsigned CompleteModeChangeBorrowed(
        void* const volatile& first, void* const volatile& second);
    static unsigned CompleteHeaderBorrowed(volatile MemoryCardHeaderCompletion& incoming);
    static unsigned BroadcastCompletion(unsigned key);
    static unsigned FinishCompletionState(volatile MemoryCard* card, unsigned key);
    static unsigned PublishCompletion(unsigned key);
    friend struct MemoryCardSaveEntries;
    friend struct MemoryCardIoEntries;
    friend struct MemoryCardStateEntries;
    static void ConfigureRequestBorrowed(
        const volatile unsigned& contextWord, const char* const volatile& name,
        void* const volatile& buffer, const volatile unsigned& size);
    void LoadBorrowed(const char* const volatile& name);
    void BeginRunBorrowed(const volatile unsigned char& changeMode);
    static void BuildLegacySavePattern(char* path);
    static void ScanLegacySavePattern(char* path, void* entry);
    static void AnnounceLegacySaveOwnership();
    void EnsureAutoSaveOverlay();
    unsigned ChooseAutoSaveAnnouncement();
    void SaveBorrowed(const char* const volatile& name);
    void PrepareSaveInfo(const char* name);
    void SerializeSaveBuffer();
    void SubmitSaveRequest();
};
static_assert(offsetof(MemoryCard, field_16) == 0x16);
static_assert(offsetof(MemoryCard, field_1b) == 0x1b);
static_assert(offsetof(MemoryCard, field_23) == 0x23);
static_assert(offsetof(MemoryCard, field_17) == 0x17);
static_assert(offsetof(MemoryCard, field_19) == 0x19);
static_assert(offsetof(MemoryCard, field_21) == 0x21);
static_assert(offsetof(MemoryCard, field_22) == 0x22);
static_assert(offsetof(MemoryCard, field_25) == 0x25);
static_assert(offsetof(MemoryCard, field_29) == 0x29);
static_assert(offsetof(MemoryCard, field_4a) == 0x4a);
static_assert(offsetof(MemoryCard, field_00) == 0x00);
static_assert(offsetof(MemoryCard, field_04) == 0x04);
static_assert(offsetof(MemoryCard, field_08) == 0x08);
static_assert(offsetof(MemoryCard, field_0c) == 0x0c);
static_assert(offsetof(MemoryCard, field_14) == 0x14);
static_assert(offsetof(MemoryCard, field_15) == 0x15);
static_assert(offsetof(MemoryCard, field_1a) == 0x1a);
static_assert(offsetof(MemoryCard, ownsUnderground2) == 0x1c);
static_assert(offsetof(MemoryCard, legacyScanPending) == 0x1d);
static_assert(offsetof(MemoryCard, field_1e) == 0x1e);
static_assert(offsetof(MemoryCard, field_1f) == 0x1f);
static_assert(offsetof(MemoryCard, field_20) == 0x20);
static_assert(offsetof(MemoryCard, field_24) == 0x24);
static_assert(offsetof(MemoryCard, field_27) == 0x27);
static_assert(offsetof(MemoryCard, field_2a) == 0x2a);
static_assert(offsetof(MemoryCard, field_2b) == 0x2b);
static_assert(offsetof(MemoryCard, field_2c) == 0x2c);
static_assert(offsetof(MemoryCard, field_2d) == 0x2d);
static_assert(offsetof(MemoryCard, field_2e) == 0x2e);
static_assert(offsetof(MemoryCard, field_2f) == 0x2f);
static_assert(offsetof(MemoryCard, field_3c) == 0x3c);
static_assert(offsetof(MemoryCard, field_44) == 0x44);
static_assert(offsetof(MemoryCard, field_48) == 0x48);
static_assert(offsetof(MemoryCard, field_4c) == 0x4c);
static_assert(offsetof(MemoryCard, field_58) == 0x58);
static_assert(offsetof(MemoryCard, field_5c) == 0x5c);
static_assert(offsetof(MemoryCard, field_cc) == 0xcc);
static_assert(offsetof(MemoryCard, field_c8) == 0xc8);
static_assert(offsetof(MemoryCard, field_d0) == 0xd0);

static_assert(offsetof(MemoryCard, field_38) == 0x38);
static_assert(offsetof(MemoryCard, field_40) == 0x40);
static_assert(offsetof(MemoryCard, field_50) == 0x50);
static_assert(offsetof(MemoryCard, field_54) == 0x54);
static_assert(offsetof(MemoryCard, field_bc) == 0xbc);
static_assert(offsetof(MemoryCard, field_c0) == 0xc0);

}  // namespace nfs::frontend
