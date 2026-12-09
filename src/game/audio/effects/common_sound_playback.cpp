#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/banks/csis_instance_registry.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/audio/banks/message_bank_runtime.h"
#include "game/audio/banks/message_bank_node_lists.h"
#include "game/audio/effects/common_sound.h"
#include "core/original.h"
#include "game/math/scalar/integer_conversion.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
int RegisterUnderMutex(void* block);
int NFS_THISCALL Guarded_831782(void* inner);
int NFS_THISCALL Parameter_4eb7d0(void* source, int index, unsigned kind);
void NFS_THISCALL SetCsisName_4b8db0(void*, void* source);

namespace {
using RawWord __attribute__((may_alias)) = unsigned;
using RawPointer __attribute__((may_alias)) = void*;

struct __attribute__((may_alias)) Voice {
    void* inner;
    int number;
    int magnitude;
    unsigned third;
    unsigned fourth;
    unsigned fifth;
};
using BuildVoice = void* NFS_THISCALL(void* voice, unsigned first, int magnitude,
                                    unsigned third, unsigned fourth);
using ReadState = int NFS_THISCALL(void* inner, int* state);

unsigned ReadWord(const void* object, unsigned offset) {
    return *reinterpret_cast<const volatile RawWord*>(
        static_cast<const unsigned char*>(object) + offset);
}
void* ReadPointer(const void* object, unsigned offset) {
    return *reinterpret_cast<RawPointer const volatile*>(
        static_cast<const unsigned char*>(object) + offset);
}
void StoreWord(void* object, unsigned offset, unsigned value) {
    *reinterpret_cast<volatile RawWord*>(
        static_cast<unsigned char*>(object) + offset) = value;
}
float ReadFloat(unsigned address) {
    return __builtin_bit_cast(float, ReadWord(reinterpret_cast<void*>(address), 0));
}
int Clamp(int value, int high) {
    if (value < 0) { return 0; }
    return value > high ? high : value;
}
int ScaleLevel(int first, int second) {
    const unsigned product = static_cast<unsigned>(first) * static_cast<unsigned>(second);
    return __builtin_bit_cast(int, product) >> 15;
}
void ReleaseVoice(void* voice) {
    if (voice != nullptr) {
        void* const inner = ReadPointer(voice, 0);
        if (inner != nullptr) {
            Guarded_831782(inner);
        }
        RegisterUnderMutex(voice);
    }
}
void SubmitVoice(void* block, unsigned type, unsigned retry) {
    auto* const device = reinterpret_cast<void*>(type);
    const void* const parameters = static_cast<unsigned char*>(block) + 4;
    if (csis_instances::Create(device, parameters, block) < 0) {
        Guarded_83198b(device, reinterpret_cast<void*>(retry));
        csis_instances::Create(device, parameters, block);
    }
}

enum class PlaybackKind { Number, Parameters, Radar };
struct PendingVoice {
    CommonSound* sound;
    void* allocation;
    const void* parameters;
    int number;
    int magnitude;
    PlaybackKind kind;
    volatile bool armed;
    void* result;
};
void ReleasePending(void* payload) {
    auto& work = *static_cast<PendingVoice*>(payload);
    if (work.armed) {
        work.armed = false;
        // Native 86b760/780/7a0 release the allocation without destroying its head.
        RegisterUnderMutex(work.allocation);
    }
}
void BuildPending(void* payload) {
    auto& work = *static_cast<PendingVoice*>(payload);
    auto& sound = *static_cast<volatile CommonSound*>(work.sound);
    void* result = work.allocation;
    if (result != nullptr) {
        if (work.kind == PlaybackKind::Parameters) {
            // Native push order: fourth, third, then first after the allocation callback.
            const unsigned fourth = ReadWord(work.parameters, 0x10);
            const unsigned third = ReadWord(work.parameters, 0x0c);
            const unsigned first = ReadWord(work.parameters, 0x04);
            result = CodeAt<BuildVoice>(0x004ac520u)(
                result, first, work.magnitude, third, fourth);
        } else {
            auto& voice = *static_cast<volatile Voice*>(result);
            if (work.kind == PlaybackKind::Radar) {
                const int level = Parameter_4eb7d0(sound.source, 3, 0);
                voice.number = 0;
                voice.magnitude = Clamp(level, 0x7fff);
                voice.third = 0;
                voice.fourth = 0;
                voice.fifth = 0;
                SubmitVoice(result, NFS_AT_INT(bss_0091489C), NFS_AT_INT(data_008F0330));
            } else {
                voice.number = Clamp(work.number, 0x7d0);
                voice.magnitude = Clamp(work.magnitude, 0x7fff);
                voice.third = 0x1000;
                voice.fourth = 0;
                SubmitVoice(result, NFS_AT_INT(bss_00914884), NFS_AT_INT(data_008F02B8));
            }
        }
    }
    if (work.kind == PlaybackKind::Radar) {
        // Native radar state zero remains active through the publication at 4b98de.
        sound.radarVoice = result;
        work.armed = false;
    } else {
        // Both one-shot paths disarm before publishing/releasing the completed voice.
        work.armed = false;
        work.result = result;
    }
}
}  // namespace

int CommonSound::Play(int number) {
    auto& sound = *static_cast<volatile CommonSound*>(this);
    if (ReadWord(reinterpret_cast<void*>(static_cast<int>(NFS_ADDR(::nfs::audio::AudioGates().masterMask))), 0) == 0 ||
        ReadWord(reinterpret_cast<void*>(NFS_AT_INT(bss_0091208C)), 0) != 0) {
        return -1;
    }
    void* const record = sound.source;
    if (record == nullptr) { return -1; }
    if (ReadPointer(record, 0x0c) == nullptr) { return 0; }
    int level = Parameter_4eb7d0(record, 1, 0);
    if (ReadFloat(NFS_AT_INT(data_008EE5B8)) > ReadFloat(NFS_AT_INT(earlySharedFloatNegativeOne))) {
        const int factor = math::IntegerConversion::ToInt32(
            static_cast<long double>(ReadFloat(NFS_AT_INT(data_008EE5B8))) *
            ReadFloat(NFS_AT_INT(rdata_008969BC)));
        level = ScaleLevel(Clamp(factor, 0x7fff), level);
        StoreWord(reinterpret_cast<void*>(NFS_AT_INT(data_008EE5B8)), 0, 0xbf800000u);
    }
    if (number == 0x13) {
        StoreWord(ReadPointer(sound.source, 0x0c), 0x10, 0x7fff);
    }
    void* const namedSource = sound.source;
    void* const naming = ReadPointer(reinterpret_cast<void*>(NFS_AT_INT(bss_00911FA8)), 0);
    SetCsisName_4b8db0(naming, namedSource);
    void* const allocation = ::nfs::audio::MessageBankRuntime::AllocateNodeLocked(0x14);
    PendingVoice work{this, allocation, nullptr, number, level, PlaybackKind::Number, true, nullptr};
    platform::RunWithRuntimeCleanup(BuildPending, ReleasePending, &work);
    sound.temporaryVoice = work.result;
    ReleaseVoice(work.result);
    sound.temporaryVoice = nullptr;
    return 0;
}

int CommonSound::PlayParameters(const void* parameters) {
    auto& sound = *static_cast<volatile CommonSound*>(this);
    if (ReadWord(reinterpret_cast<void*>(static_cast<int>(NFS_ADDR(::nfs::audio::AudioGates().masterMask))), 0) == 0) {
        return -1;
    }
    void* const record = sound.source;
    if (record == nullptr) { return -1; }
    if (ReadPointer(record, 0x0c) == nullptr) { return 0; }
    if (parameters == nullptr) { return -1; }
    const int scale = __builtin_bit_cast(int, ReadWord(parameters, 8));
    const int level = ScaleLevel(Parameter_4eb7d0(record, 1, 0), scale);
    // Native captures the naming singleton before the fresh source read.
    void* const naming = ReadPointer(reinterpret_cast<void*>(NFS_AT_INT(bss_00911FA8)), 0);
    void* const source = sound.source;
    SetCsisName_4b8db0(naming, source);
    void* const allocation = ::nfs::audio::MessageBankRuntime::AllocateNodeLocked(0x14);
    PendingVoice work{this, allocation, parameters, 0, level, PlaybackKind::Parameters, true, nullptr};
    platform::RunWithRuntimeCleanup(BuildPending, ReleasePending, &work);
    sound.temporaryVoice = work.result;
    ReleaseVoice(work.result);
    sound.temporaryVoice = nullptr;
    return -1;
}

void CommonSound::HandleMiscSound(void* message) {
    if (ReadWord(message, 0x10) != 0) { return; }
    auto& sound = *static_cast<volatile CommonSound*>(this);
    ReleaseVoice(sound.radarVoice);
    StoreWord(reinterpret_cast<void*>(NFS_AT_INT(data_008EE560)), 0, NFS_AT_INT(rdata_00896F9C));
    void* const allocation = ::nfs::audio::MessageBankRuntime::AllocateNodeLocked(0x18);
    PendingVoice work{this, allocation, nullptr, 0, 0, PlaybackKind::Radar, true, nullptr};
    platform::RunWithRuntimeCleanup(BuildPending, ReleasePending, &work);
}

void CommonSound::Update() {
    auto& sound = *static_cast<volatile CommonSound*>(this);
    void* const holder = sound.radarVoice;
    if (holder != nullptr) {
        void* const inner = ReadPointer(holder, 0);
        int state = 0;
        if (inner != nullptr) {
            MessageBankNodeLists::ReadReferenceCount(inner, &state);
        }
        if (state <= 1) {
            ReleaseVoice(sound.radarVoice);
            sound.radarVoice = nullptr;
        }
    }
    void* const record = sound.source;
    if (record != nullptr) {
        StoreWord(ReadPointer(record, 0x0c), 0x10, 0);
    }
}

}  // namespace nfs::audio
