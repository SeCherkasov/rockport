#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/voices/audio_voice_lane_storage.h"
#include "game/audio/device/audio_settings_page_storage.h"
#include "game/audio/device/audio_callback_registry_storage.h"
#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/streams/stream_chain_table.h"
#include "game/audio/mixer/mixer_lifecycle.h"
#include "game/audio/mixer/one_pole_filter_stage.h"
#include "game/audio/memory/audio_record_arena.h"
#include "game/audio/memory/codec_allocator.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
void* InitNode_8259cc(void* node);
void Insert_824500(void** head, void* node);
void InstallHandlers_8259db();
void Install_825aba();
void SetDispatch_825a40();
void SetDispatch_825a7d();
void ZeroFill_822050(void*, int);
}  // namespace nfs::audio
namespace nfs::sweep11 { int SetTablePointer_825afc(void*); }
namespace nfs::math { void StoreRatioAndComplement(void*, const int*); }

namespace nfs::audio {
constinit MixerWorkingSet mixerWorkingSet{};

namespace {
using Word = unsigned __attribute__((may_alias));
using Half = unsigned short __attribute__((may_alias));
using Byte = unsigned char;
template <class T>
T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
volatile Word& WordAt(unsigned address) { return *reinterpret_cast<volatile Word*>(address); }
volatile Byte& ByteAt(unsigned address) { return *reinterpret_cast<volatile Byte*>(address); }
void* Pointer(unsigned address) { return reinterpret_cast<void*>(address); }
int Signed(unsigned value) { return __builtin_bit_cast(int, value); }
volatile MixerSettings& Settings() {
    return *reinterpret_cast<volatile MixerSettings*>(
        NFS_AT(bss_009C230C, offsetof(MixerSettingsStorage, settings)));
}
volatile MixerScratchBuffers& Scratch() {
    return MixerWorkingSetState().scratch;
}
unsigned ChannelCount() { return WordAt(NFS_ADDR(AudioVoiceLaneState().channelCount)); }
volatile Word& ChannelFlags(unsigned index) {
    const unsigned table = WordAt(NFS_AT(bss_009C2324));
    return WordAt(table + index * 4u);
}
volatile Word& VoiceAllocation(unsigned index) { return WordAt(NFS_ADDR(MixerWorkingSetState().voiceAllocations) + index * 4u); }
volatile Word& VoiceBuffer(unsigned index) { return WordAt(NFS_ADDR(MixerWorkingSetState().voiceBuffers) + index * 4u); }
volatile Word& ChannelFilter(unsigned index) { return WordAt(NFS_ADDR(MixerWorkingSetState().channelFilters) + index * 4u); }
volatile Word& VoiceList(unsigned index) { return WordAt(NFS_ADDR(MixerWorkingSetState().voiceLists) + index * 4u); }
volatile MixerStageLink& VoiceNode(unsigned index) {
    return *reinterpret_cast<volatile MixerStageLink*>(NFS_ADDR(MixerWorkingSetState().voiceNodes) + index * 0x1cu);
}
volatile Word& RecordTable() { return WordAt(NFS_ADDR(MixerWorkingSetState().recordTable)); }
volatile MixerRecordLevels& RecordLevels(unsigned offset) {
    const unsigned table = RecordTable();
    return *reinterpret_cast<volatile MixerRecordLevels*>(table + offset);
}
void AlignPublished(volatile Word& cell, unsigned address) {
    cell = address;
    while ((cell & 0x3fu) != 0) cell = cell + 4u;
}
void ReleaseCell(volatile Word& cell) {
    const unsigned held = cell;
    if (held != 0) {
        AudioRecordArena::Release(held);
        cell = 0;
    }
}
int RoundToInt(float value) {
    int result;
    asm volatile("fistpl %0" : "=m"(result) : "t"(value) : "st");
    return result;
}
}  // namespace

__attribute__((noipa)) void MixerLifecycle::PrepareIncoming(const volatile unsigned* input) {
    CodecAllocator::SetAllocateCallback(
        CodeAddress<CodecAllocator::AllocateCallback*>(0x00822b36u));
    CodecAllocator::SetReleaseCallback(
        CodeAddress<CodecAllocator::ReleaseCallback*>(0x00822b3bu));
    sweep11::SetTablePointer_825afc(CodeAddress<void*>(0x00819670u));
    if (ByteAt(NFS_AT(bss_009C2251)) != 0) {
        const unsigned hook = WordAt(NFS_AT(bss_009C2534));
        reinterpret_cast<void(*)()>(hook)();
    }
    const unsigned source = input[0];
    for (unsigned index = 0; index != 3; ++index) {
        const unsigned value = WordAt(source + index * 4u);
        WordAt(NFS_AT(bss_009C230C, offsetof(MixerSettingsStorage, settings)) + index * 4u) = value;
    }
    ::nfs::audio::AudioLibraryMutex::Enter();
    StreamChainTable::Open();
    unsigned index = 0;
    while (Signed(index) < Signed(ChannelCount())) {
        ChannelFlags(index) = 0;
        ++index;
    }
    for (unsigned pair = 0; pair != 2; ++pair) {
        const unsigned allocation = reinterpret_cast<unsigned>(AudioRecordArena::Allocate(0x10bc));
        Scratch().allocations[pair] = allocation;
        AlignPublished(Scratch().aligned[pair], allocation + 8u);
    }
    if (Settings().adaptiveBlock != 0) {
        const unsigned bytes = static_cast<unsigned>(Settings().voiceCount) << 9;
        WordAt(NFS_ADDR(MixerWorkingSetState().adaptiveBlock)) = reinterpret_cast<unsigned>(AudioRecordArena::Allocate(bytes));
    }
    index = 0;
    while (Signed(index) < Settings().voiceCount) {
        const unsigned allocation = reinterpret_cast<unsigned>(AudioRecordArena::Allocate(0x440));
        VoiceAllocation(index) = allocation;
        AlignPublished(VoiceBuffer(index), allocation);
        ++index;
    }
    const unsigned initialRecords = Settings().recordCount;
    if (initialRecords != 0) {
        const unsigned initialChannels = ChannelCount();
        const unsigned bytes = (initialChannels * 8u + 0x5cu) * initialRecords;
        void* const block = AudioRecordArena::Allocate(bytes);
        const unsigned channels = ChannelCount();
        const unsigned records = Settings().recordCount;
        const unsigned clearBytes = (channels * 8u + 0x5cu) * records;
        RecordTable() = reinterpret_cast<unsigned>(block);
        ZeroFill_822050(block, Signed(clearBytes));
        unsigned count = Settings().recordCount;
        const unsigned table = RecordTable();
        unsigned cursor = table + count * 0x5cu;
        index = 0;
        unsigned offset = 0;
        while (Signed(index) < Signed(count)) {
            RecordLevels(offset).previousLevels = cursor;
            cursor += ChannelCount() * 4u;
            RecordLevels(offset).targetLevels = cursor;
            cursor += ChannelCount() * 4u;
            count = Settings().recordCount;
            ++index;
            offset += 0x5cu;
        }
    }
    ::nfs::audio::AudioLibraryMutex::Leave();
    Install_825aba();
    SetDispatch_825a7d();
    SetDispatch_825a40();
    InstallHandlers_8259db();
    SelectDispatch();
    index = 0;
    while (Signed(index) < Settings().voiceCount) {
        VoiceList(index) = 0;
        void* const node = const_cast<MixerStageLink*>(&VoiceNode(index));
        InitNode_8259cc(node);
        VoiceNode(index).size = 0;
        VoiceNode(index).sourceFlag = 0;
        void** const head = reinterpret_cast<void**>(NFS_ADDR(MixerWorkingSetState().voiceLists) + index * 4u);
        Insert_824500(head, node);
        void* const buffer = Pointer(VoiceBuffer(index));
        ZeroFill_822050(buffer, 0x400);
        ++index;
    }
}

__attribute__((noipa)) void MixerLifecycle::SetChannelGainIncoming(const volatile unsigned* input) {
    // Native five-word coefficient packet; the provider consumes the first
    // three, while the final two hold the input and rounded output rates.
    enum { RatioNumerator, RatioDenominator, UnitScale, RoundedRate, InputRate };
    volatile int parameters[5];
    parameters[RatioNumerator] = 0;
    parameters[RatioDenominator] = 0;
    parameters[UnitScale] = 0;
    unsigned index = 0;
    while (Signed(index) < Settings().voiceCount) {
        const float level = __builtin_bit_cast(float, input[0]);
        const float unity = NFS_OBJ(sharedUnitAndBaseInterface, .unity);
        if (level < unity) {
            if (ChannelFilter(index) == 0) {
                void* const filter = AudioRecordArena::Allocate(0x28);
                ChannelFilter(index) = reinterpret_cast<unsigned>(filter);
                OnePoleFilterStage::Initialize(static_cast<OnePoleFilterState*>(filter));
                const unsigned fresh = ChannelFilter(index);
                static_cast<volatile OnePoleFilterState*>(Pointer(fresh))->source = nullptr;
            }
            const unsigned rate = *reinterpret_cast<volatile Half*>(NFS_ADDR(AudioSettingsState().page.format.rate));
            parameters[InputRate] = Signed(rate);
            parameters[RatioDenominator] = Signed(rate << 8);
            const float freshLevel = __builtin_bit_cast(float, input[0]);
            volatile float rounded = static_cast<float>(static_cast<long double>(rate) * freshLevel);
            parameters[RoundedRate] = RoundToInt(rounded);
            parameters[RatioNumerator] = Signed(static_cast<unsigned>(parameters[RoundedRate]) << 7);
            parameters[UnitScale] = 0x100;
            void* const filter = Pointer(ChannelFilter(index));
            math::StoreRatioAndComplement(filter, const_cast<const int*>(parameters));
        } else {
            ReleaseCell(ChannelFilter(index));
        }
        ++index;
    }
}

void MixerLifecycle::Release() {
    ::nfs::audio::AudioLibraryMutex::Enter();
    StreamChainTable::Release();
    ReleaseCell(WordAt(NFS_ADDR(MixerWorkingSetState().adaptiveBlock)));
    ReleaseCell(RecordTable());
    for (unsigned pair = 0; pair != 2; ++pair) ReleaseCell(Scratch().allocations[pair]);
    unsigned index = 0;
    while (Signed(index) < Settings().voiceCount) {
        ReleaseCell(VoiceAllocation(index));
        ++index;
    }
    if (ByteAt(NFS_AT(bss_009C2251)) != 0) {
        const unsigned hook = WordAt(NFS_AT(bss_009C252C));
        reinterpret_cast<void(*)()>(hook)();
    }
    SetChannelGain(NFS_OBJ(earlySharedFloatTwo));
    ::nfs::audio::AudioLibraryMutex::Leave();
}

void MixerLifecycle::SelectDispatch() {
    const bool useSse = (ByteAt(NFS_ADDR(::nfs::audio::AudioCallbackState().library.deviceFeatureFlags)) & 2u) != 0;
    WordAt(NFS_AT(bss_009C2528)) = CodeAddress(0x00825310u);
    WordAt(NFS_AT(bss_009C2524)) = CodeAddress(0x00825270u);
    if (!useSse) WordAt(NFS_AT(bss_009C2524)) = CodeAddress(0x008251f0u);
    const bool adaptive = Settings().adaptiveBlock != 0;
    *reinterpret_cast<volatile Half*>(NFS_AT(bss_009C231C)) = 0x200;
    if (adaptive) {
        const unsigned voices = Settings().voiceCount;
        *reinterpret_cast<volatile Half*>(NFS_AT(bss_009C231C)) = static_cast<unsigned short>(voices << 9);
    }
}
}  // namespace nfs::audio
