#if defined(__x86_64__)
#include "game/audio/vehicle/helicopter_effect_sound.h"
namespace nfs::audio { void HelicopterEffectSound::ProcessUpdate() { UpdateHelicopterEffect(*this); } }
#else
#include "game/audio/vehicle/helicopter_effect_sound.h"
#include "game/runtime/properties/bounded_integer_property.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
int NFS_THISCALL Guarded_83179c(void* self, void* argument);
void NFS_THISCALL Csis_FX_Helicopter_SetHELI_Azmuth(void* self, int value);
void NFS_THISCALL Csis_FX_Helicopter_SetHELI_FX_Dry(void* self, int value);
void NFS_THISCALL Csis_FX_Helicopter_SetHELI_Rotation(void* self, int value);
void NFS_THISCALL Csis_FX_Helicopter_SetHELI_Speed(void* self, int value);
void NFS_THISCALL Csis_FX_Helicopter_SetHELI_Volume(void* self, int value);
}

namespace nfs::audio {
namespace {
template<class T> volatile T& Field(void* base, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
int Negate32(int value) {
    const unsigned bits = 0u - static_cast<unsigned>(value);
    int result;
    __builtin_memcpy(&result, &bits, sizeof(result));
    return result;
}
int HighVolume(void* levels) {
    return levels != nullptr ? static_cast<int>((Field<unsigned>(levels) >> 16) & 0x7fff) : 0;
}
using SetVoice = void NFS_THISCALL(void*, int);
}

void HelicopterEffectSound::ProcessUpdate() {
    auto* const fields = static_cast<volatile HelicopterEffectSound*>(this);
    void* const heldHelicopter = fields->helicopter;
    void* const unit = heldHelicopter != nullptr ? Field<void*>(heldHelicopter, 0x28) : nullptr;
    if (unit != nullptr && Field<unsigned char>(unit, 0x94) == 1) {
        fields->speed = math::IntegerConversion::ToInt32FromFloat(Field<float>(heldHelicopter, 0x60));
        const int distance = math::IntegerConversion::ToInt32FromFloat(Field<float>(heldHelicopter, 0x64));
        void* levels = fields->levels;
        fields->distance = distance;
        int azimuth = 0;
        if (levels != nullptr) {
            void* const world = *reinterpret_cast<void* volatile*>(NFS_AT(bss_00911FA8));
            void* const record = Field<void*>(world, 0x24);
            const unsigned raw = Field<unsigned>(levels);
            if (Field<unsigned>(record, 0x24) != 0) azimuth = static_cast<int>(raw & 0xffff);
        }
        if (distance > 100) fields->distance = 100;
        fields->rotation = Field<int>(heldHelicopter, 0x68);
        if (azimuth > 0x4000 && azimuth < 0xc000)
            fields->distance = Negate32(fields->distance);

        void* voice = fields->voice;
        if (voice == nullptr) return;
        Named<SetVoice>(&Csis_FX_Helicopter_SetHELI_Azmuth)(voice, azimuth);
        int value = fields->distance;
        voice = fields->voice;
        ::nfs::runtime::BoundedIntegerProperty::Store(voice, value, {0x1c, -100, 100});
        levels = fields->levels;
        value = HighVolume(levels);
        voice = fields->voice;
        Named<SetVoice>(&Csis_FX_Helicopter_SetHELI_Volume)(voice, value);
        levels = fields->levels;
        value = HighVolume(levels);
        voice = fields->voice;
        Named<SetVoice>(&Csis_FX_Helicopter_SetHELI_FX_Dry)(voice, value);
        value = fields->speed;
        voice = fields->voice;
        Named<SetVoice>(&Csis_FX_Helicopter_SetHELI_Speed)(voice, value);
        levels = fields->levels;
        value = 0;
        if (levels != nullptr) {
            const unsigned cents = Field<unsigned>(levels, 4) & 0xffff;
            value = CodeAt<int(int)>(0x004ea620u)(static_cast<int>(cents));
        }
        voice = fields->voice;
        ::nfs::runtime::BoundedIntegerProperty::Store(voice, value, {0x8, -8192, 8192});
        value = fields->rotation;
        voice = fields->voice;
        Named<SetVoice>(&Csis_FX_Helicopter_SetHELI_Rotation)(voice, value);
    } else {
        void* const heldVoice = fields->voice;
        if (heldVoice == nullptr) return;
        Field<unsigned>(heldVoice, 0x10) = 0;
        Field<unsigned>(fields->voice, 0x28) = 0;
    }
    void* const block = fields->voice;
    void* const target = Field<void*>(block);
    if (target != nullptr)
        Named<int NFS_THISCALL(void*, void*)>(&Guarded_83179c)(
            target, static_cast<unsigned char*>(block) + 4);
}
}  // namespace nfs::audio

#endif
