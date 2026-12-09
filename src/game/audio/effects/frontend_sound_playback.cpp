#include "game/audio/banks/csis_instance_registry.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/audio/banks/message_bank_runtime.h"
#include "game/string/formatting/formatter.h"
#include "game/audio/banks/message_bank_node_lists.h"
#include "game/audio/effects/frontend_sound.h"
#include "core/opaque.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
int RegisterUnderMutex(void* block);
namespace {
using RawPointer __attribute__((may_alias)) = void*;
struct __attribute__((may_alias)) Voice {
    void* inner;
    int number;
    int magnitude;
    unsigned third;
    unsigned fourth;
};
using Ask = int NFS_THISCALL(void*, int, int);
using Name = const char* NFS_THISCALL(void*);
}  // namespace
}  // namespace nfs::audio


namespace nfs::audio {
namespace {
int Clamp(int value, int high) {
    if (value < 0) {
        return 0;
    }
    return value > high ? high : value;
}

void FormatSource(char* buffer, int capacity, const char* format, ...) {
    __builtin_va_list arguments;
    __builtin_va_start(arguments, format);
    ::nfs::str::format::PrintfFormatter::FormatBounded(
        buffer, capacity - 1, format, arguments);
    buffer[capacity - 1] = '\0';
    __builtin_va_end(arguments);
}
}  // namespace

struct FrontEndSound::Playback {
    FrontEndSound* sound;
    void* block;
    int number;
    int magnitude;
    bool persistent;
    volatile bool pending;
};

void FrontEndSound::UnwindPlayback(void* payload) {
    auto& work = *static_cast<Playback*>(payload);
    if (work.pending) {
        work.pending = false;
        // Both native allocation scopes release only the pending allocation.
        RegisterUnderMutex(work.block);
    }
}

void FrontEndSound::PlayVoice(void* payload) {
    auto& work = *static_cast<Playback*>(payload);
    auto& sound = *static_cast<volatile FrontEndSound*>(work.sound);
    void* const made = work.block;
    if (made != nullptr) {
        auto& voice = *static_cast<volatile Voice*>(made);
        voice.number = Clamp(work.number, work.persistent ? 0x1f4 : 0x7d0);
        voice.magnitude = Clamp(work.magnitude, 0x7fff);
        voice.third = 0x1000;
        voice.fourth = 0;
        void* const device = reinterpret_cast<void*>(
            work.persistent ? NFS_AT_INT(bss_009148F8) : NFS_AT_INT(bss_0091493C));
        const void* const parameters = &static_cast<Voice*>(made)->number;
        if (csis_instances::Create(device, parameters, made) < 0) {
            void* const retry = reinterpret_cast<void*>(
                work.persistent ? NFS_AT_INT(data_008F02C8) : NFS_AT_INT(data_008F02C0));
            csis_instances::FindForRetry(device, retry);
            csis_instances::Create(device, parameters, made);
        }
    }
    if (work.persistent) {
        sound.persistentVoice = made;
        work.pending = false;
        return;
    }

    sound.temporaryVoice = made;
    // Native 4b9676 dereferences the allocation even on its null path. State
    // one is still armed for this read and is disarmed before the fetch call.
    void* const inner = *static_cast<RawPointer const volatile*>(::nfs::Opaque(made));
    work.pending = false;
    void* scratch = nullptr;
    if (inner != nullptr) {
        MessageBankNodeLists::ReadReferenceCount(inner, &scratch);
    }
    void* const parked = sound.temporaryVoice;
    if (parked != nullptr) {
        ReleaseVoice(parked);
    }
    sound.temporaryVoice = nullptr;
}

int FrontEndSound::Play(int number) {
    auto& sound = *static_cast<volatile FrontEndSound*>(this);
    if (*reinterpret_cast<const volatile int*>(static_cast<int>(NFS_ADDR(::nfs::audio::AudioGates().masterMask))) == 0) {
        return -1;
    }
    void* const current = sound.source;
    if (current == nullptr) {
        return 0;
    }
    const int magnitude = ::nfs::CodeAt<Ask>(0x004eb7d0u)(current, 2, 0);
    void* const fresh = sound.source;
    using Word __attribute__((may_alias)) = unsigned;
    const unsigned tag = reinterpret_cast<const volatile Word*>(fresh)[8];
    Name* const* const table = *static_cast<Name* const* const*>(fresh);
    const char* const name = table[2](fresh);
    auto* const line = reinterpret_cast<::nfs::copy::Bss_00911E9C*>(
        NFS_AT_INT(bss_00911E9C));
    FormatSource(line->text, sizeof(line->text),
                 reinterpret_cast<const char*>(NFS_AT_INT(rdata_00896F74)), name, tag);

    const int code = __builtin_bit_cast(int, static_cast<unsigned>(number) + 0x17u);
    *reinterpret_cast<volatile unsigned*>(NFS_AT_INT(data_008EE560)) =
        NFS_AT_INT(bss_00911E9C);
    const bool persistent = code >= 0x67 && code <= 0x76 && code != 0x6e && code != 0x6f;
    if (persistent) {
        void* const old = sound.persistentVoice;
        if (old != nullptr) {
            ReleaseVoice(old);
        }
    }
    void* const block = ::nfs::audio::MessageBankRuntime::AllocateNodeLocked(0x14);
    Playback work{this, block, number, magnitude, persistent, true};
    platform::RunWithRuntimeCleanup(PlayVoice, UnwindPlayback, &work);
    return 0;
}

void FrontEndSound::StopToken(unsigned token) {
    auto& sound = *static_cast<volatile FrontEndSound*>(this);
    if (*reinterpret_cast<const volatile int*>(static_cast<int>(NFS_ADDR(::nfs::audio::AudioGates().masterMask))) == 0) {
        return;
    }
    auto* const voice = static_cast<const volatile Voice*>(sound.persistentVoice);
    if (voice != nullptr && static_cast<unsigned>(voice->number) == token) {
        ReleaseVoice(const_cast<Voice*>(voice));
    }
}
}  // namespace nfs::audio
