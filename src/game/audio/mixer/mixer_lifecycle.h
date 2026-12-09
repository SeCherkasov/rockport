#pragma once
#include <cstddef>

namespace nfs::audio {
struct __attribute__((may_alias)) MixerSettings {
    unsigned unk_00;
    unsigned unk_04;
    unsigned char recordCount;
    unsigned char voiceCount;
    unsigned char adaptiveBlock;
    unsigned char unk_0b;
};
static_assert(sizeof(MixerSettings) == 12);
static_assert(offsetof(MixerSettings, recordCount) == 8);
static_assert(offsetof(MixerSettings, voiceCount) == 9);
static_assert(offsetof(MixerSettings, adaptiveBlock) == 10);

struct MixerSettingsStorage {
    unsigned libraryMutex;
    MixerSettings settings;
};
static_assert(offsetof(MixerSettingsStorage, settings) == 4);
static_assert(sizeof(MixerSettingsStorage) == 0x10);

struct __attribute__((may_alias)) MixerScratchBuffers {
    unsigned allocations[2];
    unsigned aligned[2];
};
static_assert(sizeof(MixerScratchBuffers) == 16);

struct __attribute__((may_alias)) MixerRecordLevels {
    unsigned char unk_00[0x34];
    unsigned previousLevels;
    unsigned targetLevels;
    unsigned char unk_3c[0x20];
};
static_assert(sizeof(MixerRecordLevels) == 0x5c);
static_assert(offsetof(MixerRecordLevels, previousLevels) == 0x34);
static_assert(offsetof(MixerRecordLevels, targetLevels) == 0x38);
struct __attribute__((may_alias)) MixerStageLink {
    unsigned pullEntry;
    unsigned releaseEntry;
    unsigned source;
    unsigned unk_0c;
    unsigned unk_10;
    unsigned unk_14;
    unsigned short size;
    unsigned char sourceFlag;
    unsigned char active;
};
static_assert(sizeof(MixerStageLink) == 0x1c);
static_assert(offsetof(MixerStageLink, size) == 0x18);
static_assert(offsetof(MixerStageLink, sourceFlag) == 0x1a);

// The mixer publishes scratch, channel buffers, and stage chains together.
// A head slot and its corresponding buffer are 0x38 bytes apart.
struct MixerWorkingSet {
    unsigned handlerSpan;
    unsigned char unk_04[0x24];
    MixerScratchBuffers scratch;
    unsigned voiceAllocations[6];
    unsigned voiceBuffers[6];
    unsigned adaptiveBlock;
    float gains[6];
    unsigned streamLevels;
    unsigned voiceLists[6];
    unsigned channelFilters[6];
    MixerStageLink voiceNodes[6];
    unsigned recordTable;
};
static_assert(offsetof(MixerWorkingSet, scratch) == 0x28);
static_assert(offsetof(MixerWorkingSet, voiceAllocations) == 0x38);
static_assert(offsetof(MixerWorkingSet, voiceBuffers) == 0x50);
static_assert(offsetof(MixerWorkingSet, adaptiveBlock) == 0x68);
static_assert(offsetof(MixerWorkingSet, gains) == 0x6c);
static_assert(offsetof(MixerWorkingSet, streamLevels) == 0x84);
static_assert(offsetof(MixerWorkingSet, voiceLists) == 0x88);
static_assert(offsetof(MixerWorkingSet, channelFilters) == 0xa0);
static_assert(offsetof(MixerWorkingSet, voiceNodes) == 0xb8);
static_assert(offsetof(MixerWorkingSet, recordTable) == 0x160);
static_assert(sizeof(MixerWorkingSet) == 0x164);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern MixerWorkingSet mixerWorkingSet;
#else
inline constexpr unsigned kComparisonMixerWorkingSet = 0x009C23C0u;
#endif

[[gnu::always_inline]] inline MixerWorkingSet& MixerWorkingSetState() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return mixerWorkingSet;
#else
    return *reinterpret_cast<MixerWorkingSet*>(kComparisonMixerWorkingSet);
#endif
}

// Owns the arena-backed mixer scratch blocks, record levels and per-voice
// stage lists. Decoder and mix routines remain independent providers.
class MixerLifecycle final {
public:
    static void Prepare(const void* settings);
    static void Release();
    static void AccumulateRecord(int slot);
    static void RetireRecord(int slot);
    static void FlushRecords(const unsigned char* list);
    static void SetChannelGain(float gain);
    static void SelectDispatch();
private:
    static void PrepareIncoming(const volatile unsigned* input);
    static void SetChannelGainIncoming(const volatile unsigned* input);
};
}  // namespace nfs::audio
