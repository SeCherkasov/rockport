#pragma once

#include <cstddef>

namespace nfs::audio {

// Observed prefixes of the four resident audio groups, not allocation sizes.
struct __attribute__((packed, aligned(2), may_alias)) AudioGroupHeader {
    volatile unsigned tag;
    volatile unsigned char format_04;
    volatile unsigned char format_05;
    unsigned char unk_06[4];
    volatile unsigned short compatibilityWord;
    volatile unsigned char kind;
    unsigned char unk_0d[4];
    unsigned char namedRecordCount;
    unsigned short maximumRecord;
    volatile unsigned sectionOffsets[9];
};
struct __attribute__((may_alias)) AudioNamedRecord {
    unsigned char name[16];
    unsigned value;
};
// Observed eight-byte entries addressed by the signed record number.
struct __attribute__((may_alias)) AudioGroupValueEntry {
    unsigned value;
    unsigned unk_04;
};
struct __attribute__((may_alias)) AudioGroup {
    unsigned unk_00[3];
    unsigned firstParameter;
    unsigned secondParameter;
    unsigned selector;
    AudioGroupHeader* header;
    unsigned short* recordOffsets;
    unsigned unk_20[3];
    AudioNamedRecord* namedRecords;
    unsigned unk_30[3];
    AudioGroupValueEntry* recordValues;
    void* entries[24];
    unsigned unk_a0[8];
    unsigned activeSlots[16];
};
static_assert(alignof(AudioGroupHeader) == 2);
static_assert(offsetof(AudioGroupHeader, compatibilityWord) == 0xa);
static_assert(offsetof(AudioGroupHeader, kind) == 0xc);
static_assert(offsetof(AudioGroupHeader, namedRecordCount) == 0x11);
static_assert(offsetof(AudioGroupHeader, maximumRecord) == 0x12);
static_assert(offsetof(AudioGroupHeader, sectionOffsets) == 0x14);
static_assert(sizeof(AudioNamedRecord) == 0x14);
static_assert(sizeof(AudioGroupValueEntry) == 8);
static_assert(offsetof(AudioGroup, firstParameter) == 0x0c);
static_assert(offsetof(AudioGroup, header) == 0x18);
static_assert(offsetof(AudioGroup, recordOffsets) == 0x1c);
static_assert(offsetof(AudioGroup, namedRecords) == 0x2c);
static_assert(offsetof(AudioGroup, recordValues) == 0x3c);
static_assert(offsetof(AudioGroup, entries) == 0x40);
static_assert(offsetof(AudioGroup, activeSlots) == 0xc0);

class AudioGroupRegistry final {
public:
    // Borrowed raw command record; no allocation or stream-track overlay.
    static int SubmitRecord(unsigned selector, void* record);
    static void* FindCommandInCurrentGroup(unsigned key, unsigned mask);
    static void* CopyRecordToCurrentArena(void* record);
    // Allocation hooks borrow the published provider and its three note words.
    static void InstallMemoryCallbacks(unsigned allocatorWord, const unsigned* noteWords);
    static void* Allocate(unsigned size);
    // Preserve the hook's raw physical reply; the default void hook promises no status.
    static int Free(void* block) __attribute__((naked, noipa));
    static void* AllocateFromProvider(unsigned size);
    static void FreeThroughProvider(void* block);
    static int CountActiveSlots(unsigned mask);
    static unsigned ResolveChannelKey(int device, int channel);
    static void SelectMostUrgentEntry();
    static void AssignChannelOwnership(void* record, int flag);
    static int AdvanceRecordAt(int index);
    static int CanRetainRecordAt(int index);
    static int ServiceCurrentRecords();
    static void RemoveRecordAt(int slot, int reason);
    static void RemoveRecordReferences(void* record);
    static void ReplaceRecordReferences(void* from, void* to);
    static void SetRecordFlag(void* record, unsigned flag);
    static void ClearCurrentRecordFlags();
    static int BroadcastValueEvent(unsigned key, unsigned value);
    static int DispatchEvent(unsigned mask, unsigned key);
    static int SelectForRequest(unsigned request);
    static unsigned ActivateBank(int index, unsigned key) __attribute__((naked, noipa));
    static int CountEntries(unsigned mask)
        __attribute__((noipa, force_align_arg_pointer));
    static void SortBanks() __attribute__((noipa, force_align_arg_pointer));
    static void SetPlaybackPaused(int pause)
        __attribute__((noipa, force_align_arg_pointer));
    static int InstallBank(unsigned char* image) __attribute__((naked, noipa));
    static int RemoveBanks(int mask) __attribute__((naked, noipa));
    static void* FindCommand(unsigned key)
        __attribute__((noipa, force_align_arg_pointer));
    // Registry command dispatch; the argument is one opaque native DWORD.
    static int SendCommand(unsigned key, int argument) __attribute__((naked, noipa));
    static int DispatchOwnerCommand(unsigned key, unsigned first, unsigned second)
        __attribute__((naked, noipa));
    static int MeasureSpanRate(unsigned mask, int count) __attribute__((naked, noipa));
    static int LargestSpanRate(int span);
    static int SetTracksPaused(unsigned mask, unsigned value)
        __attribute__((naked, noipa));
    static int StopTracks(unsigned mask) __attribute__((naked, noipa));
    // Physical EAX transport: suspended changes AL only; no full int status.
    static int Tick(unsigned char mode) __attribute__((naked, noipa));
    static void ServiceTimer(unsigned argument, int lateness) __attribute__((naked, noipa));
    static int Acquire();
    static int Release();
    static void InstallCallbacks(unsigned first, unsigned second, unsigned third);
    static int SetEntryByte(unsigned mask, unsigned value);
    static int SetNamedValue(unsigned mask, const char* name, unsigned value);
    static int GetNamedValue(unsigned mask, const char* name, unsigned* output);
    static int SetControl(unsigned value);
    static void SetGroupParameters(unsigned mask, unsigned first, unsigned second);
    static void* FindRecord(int index);
    static unsigned LookupRecordValue(int index)
        __attribute__((noipa, force_align_arg_pointer));
    static int LoadByKey(unsigned key, int which) __attribute__((noipa));

    // Native fronts borrow the caller's mutable words, including scratch reuse.
    static void InstallCallbacksIncoming(volatile unsigned* input);
    static int SetEntryByteIncoming(volatile unsigned* input);
    static int SetNamedValueIncoming(volatile unsigned* input, void* scratch);
    static int GetNamedValueIncoming(volatile unsigned* input, void* scratch);
    static int SetControlIncoming(volatile unsigned* input);
    static void SetGroupParametersIncoming(volatile unsigned* input);

private:
    static int DispatchOwnerCommandIncoming(const volatile unsigned* input)
        __attribute__((noipa, force_align_arg_pointer));
    static int MeasureSpanRateIncoming(const volatile unsigned* input)
        __attribute__((noipa, force_align_arg_pointer));
    static int TickActive(const volatile unsigned* incoming)
        __attribute__((force_align_arg_pointer));
    static void ServiceLoadedBanks();
    static int CountOccupiedSlots(const AudioGroup* group);
    static void ConsiderUrgentEntry(int index, void* record);
    static int AssignOtherChannelOwners(void* record, unsigned channel, int taken);
    static int EvaluateRecordRetirement(void* record, unsigned word, int slot);
    static void AnnounceExternalRecordRemoval(void* record, int reason);
    static void RelocateArenaRecordReferences(unsigned char* record, unsigned char* low,
                                              unsigned char* high, unsigned size);
    static void EraseRecordReference(unsigned char* table, void* record);
    static void AdvanceArenaCursor(unsigned char*& cursor, unsigned char* limit,
                                   unsigned char* slot);
    static void CopyAndTagArenaRecord(unsigned char* cursor, void* record,
                                     unsigned needed);
    static void PrepareValueEvent(unsigned key, unsigned value,
                                  unsigned* record, unsigned* entry);
    static int DispatchValueEvent(unsigned key, void* record);
    static int DispatchExistingEvent(unsigned mask, unsigned wanted, unsigned command);
    static void RenumberRecordEntries(void* record);
    static int DispatchRecordToGroups(unsigned accepted, void* record);
    static int SetTracksPausedIncoming(const volatile unsigned* input)
        __attribute__((noipa, force_align_arg_pointer));
    static int StopTracksIncoming(const volatile unsigned* input)
        __attribute__((noipa, force_align_arg_pointer));
    static int SendCommandIncoming(const volatile unsigned* input)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned ActivateBankIncoming(const volatile unsigned* input)
        __attribute__((noipa, force_align_arg_pointer));
    static int RemoveBanksIncoming(const volatile unsigned* input)
        __attribute__((noipa, force_align_arg_pointer));
    static int InstallBankIncoming(volatile unsigned* input)
        __attribute__((noipa, force_align_arg_pointer));
    static int LoadByKeyIncoming(volatile unsigned* input)
        __attribute__((noipa, force_align_arg_pointer));
};

} // namespace nfs::audio
