#include "game/audio/banks/csis_instance_registry.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/audio/banks/message_bank_runtime.h"
#include "game/audio/effects/frontend_sound.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
int RegisterUnderMutex(void* block);
void NFS_THISCALL SetCsisName_4b8db0(void* self, void* source);
namespace {
using RawPointer __attribute__((may_alias)) = void*;
using RawWord __attribute__((may_alias)) = unsigned;
struct __attribute__((may_alias)) VoiceSettings {
    void* inner;
    unsigned parameters[6];
};
using Ask = int NFS_THISCALL(void*, int, int);
using Construct = void* NFS_THISCALL(void*, unsigned, int, unsigned, unsigned);

// These native methods have no slot bounds check and use 32-bit address
// arithmetic. Keep that contract without C++ array-bound assumptions.
void* volatile& HydraulicsSlot(FrontEndSound* sound, unsigned slot) {
    return *reinterpret_cast<volatile RawPointer*>(
        reinterpret_cast<unsigned>(sound) + 0x4u + slot * 4u);
}
void* volatile& BounceSlot(FrontEndSound* sound, unsigned slot) {
    return *reinterpret_cast<volatile RawPointer*>(
        reinterpret_cast<unsigned>(sound) + 0x14u + slot * 4u);
}
}  // namespace

struct FrontEndSound::VoiceCreation {
    enum Kind { Hydraulics, Bounce, Parameters } kind;
    FrontEndSound* sound;
    void* block;
    unsigned slot;
    int setting;
    void* parameters;
    volatile bool pending;
};

void FrontEndSound::UnwindVoice(void* payload) {
    auto& work = *static_cast<VoiceCreation*>(payload);
    if (work.pending) {
        work.pending = false;
        RegisterUnderMutex(work.block);
    }
}

void FrontEndSound::CreateVoice(void* payload) {
    auto& work = *static_cast<VoiceCreation*>(payload);
    void* made = work.block;
    if (work.kind == VoiceCreation::Parameters) {
        if (made != nullptr) {
            auto* const words = static_cast<const volatile RawWord*>(work.parameters);
            const unsigned fourth = words[4];
            const unsigned third = words[3];
            const unsigned first = words[1];
            made = ::nfs::CodeAt<Construct>(0x004ac6e0u)(
                made, first, work.setting, third, fourth);
        }
        // The parameter constructor's credit ends before ownership transfer.
        work.pending = false;
        auto& sound = *static_cast<volatile FrontEndSound*>(work.sound);
        sound.temporaryVoice = made;
        if (made != nullptr) {
            ReleaseVoice(made);
        }
        sound.temporaryVoice = nullptr;
        return;
    }

    if (made != nullptr) {
        auto& voice = *static_cast<volatile VoiceSettings*>(made);
        voice.parameters[0] = 0;
        voice.parameters[1] = 0;
        voice.parameters[2] = 0;
        voice.parameters[3] = static_cast<unsigned>(work.setting);
        const bool hydraulics = work.kind == VoiceCreation::Hydraulics;
        if (hydraulics) {
            voice.parameters[4] = 0;
            voice.parameters[5] = 0;
        }
        void* const device = reinterpret_cast<void*>(
            hydraulics ? NFS_AT_INT(bss_0091484C) : NFS_AT_INT(bss_0091483C));
        const void* const parameters = static_cast<VoiceSettings*>(made)->parameters;
        if (csis_instances::Create(device, parameters, made) < 0) {
            void* const retry = reinterpret_cast<void*>(
                hydraulics ? NFS_AT_INT(data_008F0300) : NFS_AT_INT(data_008F0310));
            csis_instances::FindForRetry(device, retry);
            csis_instances::Create(device, parameters, made);
        }
    }
    if (work.kind == VoiceCreation::Hydraulics) {
        HydraulicsSlot(work.sound, work.slot) = made;
    } else {
        BounceSlot(work.sound, work.slot) = made;
    }
    work.pending = false;
}

void FrontEndSound::EnsureHydraulicsVoice(int kind, unsigned slot) {
    if (HydraulicsSlot(this, slot) != nullptr) {
        return;
    }
    const int setting = kind == 3 ? 2 : 1;
    *reinterpret_cast<volatile unsigned*>(NFS_AT_INT(data_008EE560)) =
        NFS_AT_INT(rdata_008969F0);
    void* const block = ::nfs::audio::MessageBankRuntime::AllocateNodeLocked(0x1c);
    VoiceCreation work{VoiceCreation::Hydraulics, this, block, slot, setting, nullptr, true};
    platform::RunWithRuntimeCleanup(CreateVoice, UnwindVoice, &work);
}

void FrontEndSound::ActivateHydraulicsVoice(unsigned slot) {
    void* const voice = HydraulicsSlot(this, slot);
    if (voice != nullptr) {
        static_cast<volatile RawWord*>(voice)[3] = 1;
    }
}

void FrontEndSound::EnsureBounceVoice(int slot) {
    const unsigned index = static_cast<unsigned>(slot);
    if (BounceSlot(this, index) != nullptr) {
        return;
    }
    *reinterpret_cast<volatile unsigned*>(NFS_AT_INT(data_008EE560)) =
        NFS_AT_INT(rdata_00896A04);
    void* const block = ::nfs::audio::MessageBankRuntime::AllocateNodeLocked(0x14);
    VoiceCreation work{VoiceCreation::Bounce, this, block, index, 0, nullptr, true};
    platform::RunWithRuntimeCleanup(CreateVoice, UnwindVoice, &work);
}

int FrontEndSound::PlayParameters(void* parameters) {
    auto& sound = *static_cast<volatile FrontEndSound*>(this);
    if (*reinterpret_cast<const volatile int*>(static_cast<int>(NFS_ADDR(::nfs::audio::AudioGates().masterMask))) == 0) {
        return -1;
    }
    void* const current = sound.source;
    if (current == nullptr) {
        return -1;
    }
    if (static_cast<const volatile RawWord*>(current)[3] == 0) {
        return 0;
    }
    if (parameters == nullptr) {
        return -1;
    }
    const unsigned scale = static_cast<const volatile RawWord*>(parameters)[2];
    const int magnitude = ::nfs::CodeAt<Ask>(0x004eb7d0u)(current, 2, 0);
    const unsigned product = static_cast<unsigned>(magnitude) * scale;
    const int level = __builtin_bit_cast(int, product) >> 15;
    void* const manager = *reinterpret_cast<RawPointer const volatile*>(
        NFS_AT_INT(bss_00911FA8));
    void* const fresh = sound.source;
    SetCsisName_4b8db0(manager, fresh);
    void* const block = ::nfs::audio::MessageBankRuntime::AllocateNodeLocked(0x14);
    VoiceCreation work{VoiceCreation::Parameters, this, block, 0, level, parameters, true};
    platform::RunWithRuntimeCleanup(CreateVoice, UnwindVoice, &work);
    return -1;
}
}  // namespace nfs::audio
