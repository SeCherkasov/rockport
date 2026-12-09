#if defined(__x86_64__)
#include "game/audio/vehicle/gearbox_sound.h"
namespace nfs::audio {
void GearboxSound::BuildExtraVoice() { BuildGearboxExtraVoice(*this); }
void GearboxSound::Update() { UpdateGearboxSound(*this); }
}
#else
#include "game/audio/state/sound_dispatch_tables.h"
#include "game/audio/banks/message_bank_runtime.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/audio/banks/message_bank_node_lists.h"
#include "game/audio/vehicle/gearbox_sound_construction.h"
#include "game/audio/vehicle/gearbox_sound.h"
#include "game/attrib/instances/default_value.h"
#include "game/audio/curves/sound_curves.h"
#include "game/audio/vehicle/shift_sound_controller.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::audio {
int RegisterUnderMutex(void*);
int NFS_THISCALL Guarded_831782(void*);
}
namespace nfs::audio {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
using SwitchVoiceConstructor = void* NFS_THISCALL(
    void*, int, unsigned, int, int, unsigned, int, int);
void LockedFree(void* block) {
    RegisterUnderMutex(block);
}
void LockedDestroy(void* object) {
    Guarded_831782(object);
}
void LockedRead(void* object, unsigned* out) {
    MessageBankNodeLists::ReadReferenceCount(object, out);
}
bool StillInUse(void* node) {
    if (node == nullptr) {
        return false;
    }
    void* const object = At<void*>(node, 0x00);
    if (object == nullptr) {
        return false;
    }
    unsigned users = 0;
    LockedRead(object, &users);
    return static_cast<int>(users) > 1;
}
void ReleaseNode(void*& slot) {
    void* const node = slot;
    if (node != nullptr) {
        void* const object = At<void*>(node, 0x00);
        if (object != nullptr) {
            LockedDestroy(object);
        }
        LockedFree(node);
    }
    slot = nullptr;
}
}  // namespace

void GearboxSound::BuildExtraVoice() {
    if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0) {
        return;
    }
    const unsigned level = At<unsigned>(shifting, 0x68);
    void* data = attributes->ValuePointer(0x34beca33u, 0);
    if (data == nullptr) {
        data = attrib::DefaultValuePtr(4);
    }
    const int weight = At<int>(data, 0x0);
    const int scale = math::IntegerConversion::ToInt32(
        sound_curves::Gearbox().Sample(level));
    const int scaled = (scale * weight) >> 15;
    void* const handle = PackedState();
    const int gain =
        handle != nullptr ? (At<int>(handle, 0xc) & 0x7fff) : 0;
    const int volume = (gain * scaled) >> 15;
    void* node = ::nfs::audio::MessageBankRuntime::AllocateNodeLocked(0x20);
    if (node != nullptr) {
        gearbox_detail::ConstructNode(node, [&] {
            void* const owner = PackedState();
            unsigned sample = 0;
            if (owner != nullptr) {
                using RawWord __attribute__((may_alias)) = unsigned;
                const unsigned word = *static_cast<const volatile RawWord*>(owner);
                if (At<void*>(At<void*>(NFS_OBJ(bss_00911FA8, .field_00), 0x24),
                              0x24) != nullptr) {
                    sample = word & 0xffff;
                }
            }
            void* const record = base.car;
            const float pitch = At<float>(record, 0x64);
            void* const entry = At<void*>(record, 0xd8);
            node = ::nfs::CodeAt<SwitchVoiceConstructor>(0x004d3410u)(
                node, 0, At<unsigned>(entry, 0x94), math::IntegerConversion::ToInt32(pitch),
                volume, sample, 0, 0);
        });
    }
    extraVoice = node;
}

void GearboxSound::Update() {
    if (!StillInUse(extraVoice)) {
        ReleaseNode(extraVoice);
    }
    if (!StillInUse(attributeVoice)) {
        ReleaseNode(attributeVoice);
    }
    if (!StillInUse(disengageVoice)) {
        ReleaseNode(disengageVoice);
    }
    if (!StillInUse(secondDisengageVoice)) {
        ReleaseNode(secondDisengageVoice);
    }

    if (shifting->expired != 0) {
        PlayShift();
    }
    if (shifting->upStarted != 0) {
        PlayDisengage();
    }
    if (shifting->engaged != 0) {
        PlaySecondDisengage();
    }
    if (shifting->unk_2f != 0) {
        PlayAttributeShift();
    }
    if (shifting->unk_30 != 0) {
        BuildExtraVoice();
    }
    if (shifting->neutral != 0) {
        PlayWhine();
    } else {
        ReleaseNode(whineVoice);
    }
    if (shifting->throttleRaised != 0) {
        PlayBrakeMash();
        return;
    }
    ReleaseNode(brakeVoice);
}

GearboxSound* GearboxSound::Initialize() {
    auto& b = *reinterpret_cast<volatile SoundController*>(&base);
    b.unk_1c = 0;
    b.car = nullptr;
    b.owner = nullptr;
    b.output = nullptr;
    b.unk_10 = 0;
    b.unk_04 = 0;
    b.unk_08 = 0;
    *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009142D8)) = 0;
    *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009142DC)) = 0;
    static_cast<volatile GearboxSound*>(this)->unk_24 = nullptr;
    b.vtable = ::nfs::audio::kGearboxSoundDispatch.Address();
    static_cast<volatile GearboxSound*>(this)->shiftVoice = nullptr;
    static_cast<volatile GearboxSound*>(this)->brakeVoice = nullptr;
    static_cast<volatile GearboxSound*>(this)->disengageVoice = nullptr;
    static_cast<volatile GearboxSound*>(this)->secondDisengageVoice = nullptr;
    static_cast<volatile GearboxSound*>(this)->attributeVoice = nullptr;
    static_cast<volatile GearboxSound*>(this)->extraVoice = nullptr;
    static_cast<volatile GearboxSound*>(this)->whineVoice = nullptr;
    static_cast<volatile GearboxSound*>(this)->shifting = nullptr;
    static_cast<volatile GearboxSound*>(this)->settings = nullptr;
    static_cast<volatile GearboxSound*>(this)->attributes = nullptr;
    return this;
}
}  // namespace nfs::audio

#endif
