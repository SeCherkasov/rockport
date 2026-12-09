#if defined(__x86_64__)
#include "game/audio/vehicle/carsfx_turbo.h"
namespace nfs::audio {
int TurboSound::UpdateSpool(const volatile float& step) { return UpdateTurboSpool(*this, step); }
}
#else
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/curves/gain_curve_tables.h"
#include "game/audio/legacy/cpathline.h"
#include "game/audio/vehicle/carsfx_turbo.h"
#include "core/original.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
template<class T> volatile T& Field(void* p, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(p) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
float FromBits(unsigned bits) { float value; __builtin_memcpy(&value, &bits, 4); return value; }
}
int TurboSound::UpdateSpool(const volatile float& stepCell) {
    auto* const fields = static_cast<volatile TurboSound*>(this);
    if (CodeAt<unsigned char()>(0x004ae8b0u)() == 0) {
        if (fields->boost > Global<float>(NFS_AT(earlySharedFloat0p01))) {
            const long double gain = fields->boost;
            fields->meter = static_cast<float>(gain + fields->meter);
        } else {
            void* drain = CodeAt<void* NFS_THISCALL(void*, unsigned, int)>(0x00454810u)(
                fields->attributes, 0xfdf3bc20u, 0);
            if (drain == nullptr) drain = CodeAt<void*(unsigned)>(0x006269b0u)(4);
            fields->meter = static_cast<float>(static_cast<long double>(fields->meter) - Field<float>(drain));
        }
    }
    long double meter = fields->meter;
    void* const holder = fields->attributes;
    const bool positive = meter > Global<float>(NFS_AT(sharedFloatZero));
    const float ceiling = Field<float>(Field<void*>(holder, 8), 0x14);
    if (!positive) meter = Global<float>(NFS_AT(sharedFloatZero));
    if (ceiling < meter) meter = ceiling;
    fields->meter = static_cast<float>(meter);
    const int clock = math::IntegerConversion::ToInt32(Field<float>(fields->source, 0x64));
    const int elapsed = static_cast<int>(static_cast<unsigned>(clock) - 1000u);
    const long double wideSeconds = static_cast<long double>(elapsed) * Global<float>(NFS_AT(earlySharedFloat0p01));
    const float seconds = static_cast<float>(wideSeconds);
    float fraction;
    if (!(wideSeconds > Global<float>(NFS_AT(sharedFloatZero)))) fraction = Global<float>(NFS_AT(sharedFloatZero));
    else if (Global<float>(NFS_AT(sharedUnitAndBaseInterface)) < seconds) fraction = Global<float>(NFS_AT(sharedUnitAndBaseInterface));
    else fraction = seconds;
    const float factor = static_cast<float>(static_cast<long double>(fraction) *
        Global<float>(NFS_AT(rdata_00897D98)) + Global<float>(NFS_AT(rdata_00897D9C)));
    const volatile float allowedCell = static_cast<float>(static_cast<long double>(factor) *
        Field<float>(Field<void*>(holder, 8), 0x14));
    const float allowed = allowedCell;
    if (!(meter > Global<float>(NFS_AT(sharedFloatZero)))) meter = Global<float>(NFS_AT(sharedFloatZero));
    if (allowed < meter) meter = allowed;
    fields->meter = static_cast<float>(meter);
    void* const record = Field<void*>(holder, 8);
    const long double wideAllowed = static_cast<long double>(factor) * Field<float>(record, 0x14);
    bool started = false;
    if (meter == wideAllowed && fields->flourishing == 0) {
        fields->flourishing = 1;
        cPathLine::ClearStages(stages);
        ::nfs::audio::cPathLine::AddStage(stages, 0, 0, 1000, 0);
        ::nfs::audio::cPathLine::AddStage(stages, 0, FromBits(0x4399999a), 2000, 0);
        started = true;
    }
    if (!started && !(meter == Field<float>(record, 0x14)) && fields->flourishing != 0)
        fields->flourishing = 0;
    void* const tailHolder = fields->attributes;
    fields->fraction = static_cast<float>(static_cast<long double>(fields->meter) /
        Field<float>(Field<void*>(tailHolder, 8), 0x14));
    fields->reward = Field<int>(Field<void*>(tailHolder, 8), 0x10);
    if (fields->flourishing != 0) {
        const float step = stepCell;
        cPathLine::Update(stages, step);
        const int row = math::IntegerConversion::ToInt32(fields->shape);
        const unsigned sample = static_cast<unsigned>(gainCurveStorage.ShapeWord(row).value_or(0));
        const unsigned reward = static_cast<unsigned>(fields->reward);
        fields->reward = static_cast<int>(sample * reward) >> 15;
    }
    return 0;
}
}  // namespace nfs::audio

#endif
