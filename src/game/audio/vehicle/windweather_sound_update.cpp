#if defined(__x86_64__)
#include "game/audio/vehicle/windweather_sound.h"
namespace nfs::audio {
void WindWeatherSound::Update() { UpdateWindWeatherSound(*this); }
void WindWeatherSound::Publish() { PublishWindWeatherSound(*this); }
}
#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/vehicle/windweather_sound.h"
#include "game/audio/curves/sound_curves.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
template<class T> volatile T& Field(void* object, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
}
long double WindWeatherSound::Speed(void* state) {
    const long double z = Field<float>(state, 0x58);
    const long double y = Field<float>(state, 0x54);
    const long double x = Field<float>(state, 0x50);
    return SquareRoot((x * x + y * y) + z * z) *
        *reinterpret_cast<volatile float*>(NFS_AT(sharedMilesPerHourPerMetrePerSecond));
}
void WindWeatherSound::Update() {
    auto* const fields = static_cast<volatile WindWeatherSound*>(this);
    if (fields->record == nullptr) {
        using Prepare = void NFS_THISCALL(void*);
        Prepare* const prepare = reinterpret_cast<Prepare**>(fields->table)[0x34 / 4];
        prepare(this);
    }
    // Preparation may replace the source: this load follows its callback.
    void* const state = Field<void*>(fields->compatibleSource, 0x34);
    volatile float input = Speed(state);  // Mandatory native 4DBB74 FSTP32.
    const float held = input;
    fields->gain = sound_curves::WeatherGain().Sample(
        __builtin_bit_cast(unsigned, held));  // Native FSTP32 owner2C.
}
void WindWeatherSound::Publish() {
    auto* const fields = static_cast<volatile WindWeatherSound*>(this);
    WindWeatherRecord* const held = fields->record;
    if (held == nullptr) return;
    void* const packed = fields->levels;
    const unsigned count = packed != nullptr ? Field<unsigned>(packed) & 0x7fffu : 0;
    // Native FILD32*FLOAT stays wide until the accepted integer conversion.
    int volume = math::IntegerConversion::ToInt32(
        static_cast<long double>(static_cast<int>(count)) * fields->gain);
    if (volume < 0) volume = 0;
    else if (volume > 0x7fff) volume = 0x7fff;
    static_cast<volatile WindWeatherRecord*>(held)->volume = volume;
    static_cast<volatile WindWeatherRecord*>(fields->record)->rate = 0xfa0;
    static_cast<volatile WindWeatherRecord*>(fields->record)->word10 = 0;
    WindWeatherRecord* const final = fields->record;
    void* const inner = static_cast<volatile WindWeatherRecord*>(final)->inner;
    if (inner != nullptr)
        CodeAt<void NFS_THISCALL(void*, void*)>(0x0083179cu)(
            inner, reinterpret_cast<unsigned char*>(final) + 4);
}
}  // namespace nfs::audio

#endif
