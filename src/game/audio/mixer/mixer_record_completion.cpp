#include "game/audio/voices/audio_voice_lane_storage.h"
#include "game/audio/mixer/mixer_lifecycle.h"
#include "game/audio/voices/voice_description_table.h"
#include "game/audio/memory/audio_record_arena.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
template<class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template<class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Both original FP loops stay together; no partial value crosses a call.
__attribute__((optimize("no-tree-loop-distribute-patterns")))
void AccumulateRecordLevels(unsigned char* cell) {
    const int width = Global<int>(NFS_ADDR(AudioVoiceLaneState().channelCount));
    for (int i = 0; i < width; ++i) {
        const float* const from = At<const float*>(cell, 0x34);
        float* const into = Global<float*>(NFS_ADDR(MixerWorkingSetState().streamLevels));
        into[i] += from[i] * At<float>(cell, 0x3c);
    }
    const int channels = NFS_OBJ(bss_009C2319);
    for (int i = 0; i < channels; ++i) {
        reinterpret_cast<float*>(::nfs::OpaqueAt(NFS_ADDR(MixerWorkingSetState().gains)))[i] +=
            At<float>(cell, 4 + i * 4) * At<float>(cell, 0x3c);
    }
}

void ReleaseFinishHooks(unsigned char* cell) {
    for (;;) {
        void* const link = At<void*>(cell, 0x40);
        void (*const finish)(void*) = At<void (*)(void*)>(link, 4);
        if (finish != nullptr) {
            finish(link);
        }
        void* const head = At<void*>(cell, 0x40);
        void* const next = At<void*>(head, 8);
        ::nfs::audio::AudioRecordArena::Release(reinterpret_cast<unsigned>(head));
        At<void*>(cell, 0x40) = next;
        if (next == nullptr) {
            break;
        }
    }
}

using SettleRecord = void(int slot);
}  // namespace

__attribute__((optimize("no-tree-loop-distribute-patterns")))
void MixerLifecycle::AccumulateRecord(int slot) {
    unsigned char* const cell =
        Global<unsigned char*>(NFS_ADDR(MixerWorkingSetState().recordTable)) + slot * 0x5c;
    AccumulateRecordLevels(cell);
    ReleaseFinishHooks(cell);
    At<unsigned char>(cell, 0) = 0u;
}

void MixerLifecycle::RetireRecord(int slot) {
    AccumulateRecord(slot);
    Global<SettleRecord*>(NFS_AT(bss_009C2314))(slot);
}

void MixerLifecycle::FlushRecords(const unsigned char* list) {
    const short* slot = reinterpret_cast<const short*>(list + 0x4);
    for (int i = 0; i < static_cast<int>(list[0]); ++i, ++slot) {
        AccumulateRecord(*slot);
        VoiceDescriptionTable::SettleGroupClaim(*slot);
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00822e1a, nfs::audio::MixerLifecycle::AccumulateRecord);
NFS_DIAGNOSTIC_CODE(0x00822e1a, nfs::audio::MixerLifecycle::AccumulateRecord);
NFS_BIND_CODE(0x008230f4, nfs::audio::MixerLifecycle::RetireRecord);
NFS_DIAGNOSTIC_CODE(0x008230f4, nfs::audio::MixerLifecycle::RetireRecord);
NFS_BIND_CODE(0x00823763, nfs::audio::MixerLifecycle::FlushRecords);
NFS_DIAGNOSTIC_CODE(0x00823763, nfs::audio::MixerLifecycle::FlushRecords);
