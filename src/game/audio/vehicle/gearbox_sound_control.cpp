#include "game/audio/vehicle/shift_sound_limit.h"
#if defined(__x86_64__)
#include "game/audio/vehicle/gearbox_sound.h"
namespace nfs::audio {
void GearboxSound::PublishLimit() { PublishGearboxLimit(*this); }
void GearboxSound::SilenceVoices() { SilenceGearboxVoices(*this); }
}
#else
#include "game/audio/effects/sfx_object.h"
#include "game/audio/vehicle/gearbox_sound.h"
#include "game/audio/vehicle/eax_car.h"
#include "game/audio/vehicle/shift_sound_controller.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/attrib/instances/default_value.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
unsigned char g_EAXIsPaused();
int NFS_THISCALL Guarded_83179c(void*, void*);

namespace {
using RawWord __attribute__((may_alias)) = unsigned;
using RawPointer __attribute__((may_alias)) = void*;

void SilenceVoice(void* volatile& slot, unsigned levelOffset) {
    void* const node = slot;
    if (node == nullptr) {
        return;
    }
    *reinterpret_cast<volatile RawWord*>(
        static_cast<unsigned char*>(node) + levelOffset) = 0;
    void* const current = slot;
    void* const handle = *static_cast<RawPointer const volatile*>(current);
    if (handle != nullptr) {
        Guarded_83179c(handle, static_cast<unsigned char*>(current) + 4);
    }
}

attrib::CollectionHandle* AttributeArray(const GearboxSound& sound) {
    auto* const car = static_cast<EaxCar*>(
        static_cast<const volatile GearboxSound&>(sound).base.car);
    return static_cast<volatile EaxCar*>(car)->record != nullptr
               ? &car->engineAudio
               : &car->attributes;
}

void PublishValue(GearboxSound* sound, const unsigned* words, unsigned kind) {
    const auto* const source = reinterpret_cast<const volatile RawWord*>(words);
    const unsigned first = source[0];
    const unsigned second = source[1];
    const unsigned third = source[2];
    const unsigned fourth = source[3];
    SFXObj::PostAsset(sound, first, second, third, fourth, kind, 4, ~0u, 1);
}
}  // namespace

void GearboxSound::PublishLimit() {
    auto& sound = *static_cast<volatile GearboxSound*>(this);
    const int state = static_cast<volatile ShiftSoundController*>(sound.shifting)->state;
    int* const output = sound.base.output;
    static_cast<volatile int*>(output)[7] = ShiftSoundLimit(state);
}

void* GearboxSound::MarkPackedStateDirty() {
    void* const packed = reinterpret_cast<void*>(
        static_cast<volatile GearboxSound*>(this)->base.unk_10);
    if (packed != nullptr) {
        static_cast<volatile RawWord*>(packed)[0xf] = 1;
    }
    return packed;
}

void GearboxSound::SilenceVoices() {
    if (g_EAXIsPaused() == 0) {
        return;
    }
    auto& sound = *static_cast<volatile GearboxSound*>(this);
    SilenceVoice(sound.extraVoice, 0x10);
    SilenceVoice(sound.attributeVoice, 0x10);
    SilenceVoice(sound.shiftVoice, 0x08);
    SilenceVoice(sound.brakeVoice, 0x08);
    SilenceVoice(sound.disengageVoice, 0x10);
    SilenceVoice(sound.secondDisengageVoice, 0x10);
    SilenceVoice(sound.whineVoice, 0x0c);
}

void GearboxSound::PublishAttributes() {
    void* source = *reinterpret_cast<RawPointer const volatile*>(
        NFS_AT_INT(bss_009142A0));
    if (source == nullptr) {
        auto* const car = static_cast<EaxCar*>(
            static_cast<volatile GearboxSound*>(this)->base.car);
        source = &car->sampleSelection;
    }
    const auto* const words = reinterpret_cast<const unsigned*>(
        *reinterpret_cast<const volatile RawWord*>(
            static_cast<const unsigned char*>(source) + 8));
    PublishValue(this, words, 0xb);

    // Native 4e86e5 probes once before the index-zero loop probe at 4e8703.
    if (attrib::ValueCount<0xee501c6au>(AttributeArray(*this)) == 0) {
        return;
    }
    unsigned index = 0;
    for (;;) {
        if (index >= attrib::ValueCount<0xee501c6au>(AttributeArray(*this))) {
            return;
        }
        const auto* value = static_cast<const unsigned*>(
            AttributeArray(*this)->ValuePointer(0xee501c6au, static_cast<int>(index)));
        if (value == nullptr) {
            value = static_cast<const unsigned*>(attrib::DefaultValuePtr(0x10));
        }
        PublishValue(this, value, 1);
        ++index;
    }
}
}  // namespace nfs::audio

#endif
