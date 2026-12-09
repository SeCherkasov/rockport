#include "game/render/particles/xbox360_particles.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/render/device/scene_effect_settings.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/fill.h"
#include "game/render/particles/particle.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/render/particles/emittersystem.h"
#include "game/render/particles/emitter.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/pools/objpool.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
float* MultiplyAdd3IntoFirst(float* result, const float* base, const float* direction, float amount);
void TransformFourVector(const float* vector, const void* matrix, float* result);
}  // namespace nfs::math



// EmitterSystem, zEcstasy.obj: the per-frame walk over every live particle
// (0x00508C30, called last from EmitterSystem::Update at 0x0050D320).

namespace nfs::render {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double Wide(float value) { return value; }

}  // namespace

// 0x0045F640, bScaleAdd: cdecl (result, base, direction, amount), answers
// result (not read here).
using ScaleAddFn = float*(float* result, const float* base,
                                      const float* direction, float amount);
// 0x004FA510: cdecl (vector[4], matrix 4x4, result[4]).
using TransformCurveFn = void(const float* vector, const void* matrix,
                                     float* result);
// 0x00463CA0, Pool_Free: cdecl (pool, block).
using PoolFreeFn = void(void* pool, void* block);

namespace {

// 0x00509202..0x0050922B and 0x005091AF..0x005091DC: the particle leaves
// its kind's count (word +0x1E of the emitter indexes the words from +0x4
// of the system), the system's total and the emitter's count (word +0x1C),
// is unlinked and goes back to the pool at [0x00916060]. Save the next
// link before the count stores. The age path reloads previous then next;
// the threshold path reloads next then previous after those stores.
template <bool PreviousFirst>
inline unsigned char* RetireParticle(void* self, void* emitter,
                                         unsigned char* particle) {
    auto* const source = static_cast<Emitter*>(emitter);
    const unsigned kind = source->field_1e;
    unsigned* const counter = ParticleKindCounter(self, kind);
    const unsigned left = counter != nullptr ? *counter - 1u : 0u;
    __asm__ volatile("" ::: "memory");
    auto* const link = reinterpret_cast<ParticlePrefix*>(particle);
    unsigned char* const following = static_cast<unsigned char*>(link->next);
    __asm__ volatile("" ::: "memory");
    if (counter != nullptr) *counter = left;
    __asm__ volatile("" ::: "memory");
    ::nfs::StoreWord(self, 0, ParticleReadWord(self, 0) - 1u);
    __asm__ volatile("" ::: "memory");
    source->field_1c = static_cast<unsigned short>(source->field_1c - 1u);
    __asm__ volatile("" ::: "memory");
    void* next;
    void* prev;
    if constexpr (PreviousFirst) {
        prev = link->previous;
        __asm__ volatile("" ::: "memory");
        next = link->next;
    } else {
        next = link->next;
        __asm__ volatile("" ::: "memory");
        prev = link->previous;
    }
    ::nfs::StoreWord(prev, 0, next);
    __asm__ volatile("" ::: "memory");
    ::nfs::StoreWord(next, 4, prev);
    __asm__ volatile("" ::: "memory");
    ::nfs::CodeAt<PoolFreeFn>(0x00463ca0u)(NFS_OBJ(bss_00916060),
                                            particle);
    return following;
}

// 0x00509100..0x00509171: a colour channel from _ftol, clamped to 0..255
// with signed compares.
inline unsigned ClampColourChannel(int value) {
    if (value <= 0) return 0;
    if (value > 0xff) return 0xff;
    return static_cast<unsigned>(value);
}

}  // namespace

// 0x00508C30, 1603 bytes. EmitterSystem::UpdateParticles: nothing unless
// the switch at 0x008F86EC is on and the system's total (+0x0) is not zero.
// seconds*1024 through _ftol gives the ticks of this frame. Each group in the
// ring at +0x378 without flag 0x20000 in +0x18 that is not close enough
// (0x00504000 on +0x50, reach +0x64, mode 0, 0.7) has every emitter's
// particles killed through the system at 0x009166C0. Otherwise every
// particle of every emitter (ring +0x8, particles in ring +0x80) either
// dies of age (word +0x68 not above the ticks) or is aged: UV animation,
// drag, gravity or acceleration, position, the size curve (emitter data
// +0x60) and the colour curve (+0x20) evaluated at {t^3, t^2, t, 1}, and a
// fade below the data's alpha threshold kills it. The data fields are
// cached per data pointer across emitters and groups, starting from zero.
// Thiscall, `ret 4`.
void EmitterSystem::UpdateParticles(float seconds) {
    EmitterSystem* const self = this;
    EmitterSystem* const obj = this;
    if (::nfs::render::ParticleEmissionEnabled() == 0) return;
    if (obj->field_0 == 0) return;
    const int ticks =
        ::nfs::math::IntegerConversion::ToInt32(Wide(seconds) * Constant(NFS_AT(sharedFloat1024)));

    // The cache, zeroed at 0x00508C7E..0x00508C9F.
    float drag = 0.0f;        // [esp+0x2c], data +0xa8
    float gravity = 0.0f;     // [esp+0x24], data +0x108
    float lifetime = 0.0f;    // [esp+0x60], data +0xbc
    void* sizeCurve = nullptr;     // [esp+0x6c], data0 +0x60
    void* colourCurve = nullptr;   // [esp+0x7c], data0 +0x20
    // Read from its slot per particle, as the original does at 0x00508DAE;
    // a plain bool lets GCC unswitch the particle loop into two copies.
    volatile bool animated = false;  // [esp+0x17]
    float animRate = 0.0f;         // [esp+0x64], (float) data byte +0x94
    int frames = 0;                // [esp+0x74], data +0x90
    void* cached = nullptr;        // [esp+0x78]

    unsigned char* const groups = reinterpret_cast<unsigned char*>(&obj->field_378);
    for (unsigned char* group = At<unsigned char*>(groups, 0x0);
         group != groups; group = At<unsigned char*>(group, 0x0)) {
        unsigned char* const emitters = group + 0x8;
        // 0x00508CB5..0x00508D04: out of reach, every particle goes.
        if ((At<unsigned>(group, 0x18) & 0x20000u) == 0 &&
            IsWithinRange(
                reinterpret_cast<const float*>(group + 0x50),
                At<float>(group, 0x64), 0u, 0.7f) == 0) {
            for (unsigned char* emitter = At<unsigned char*>(emitters, 0x0);
                 emitter != emitters;
                 emitter = At<unsigned char*>(emitter, 0x0)) {
                EmitterSystem::Current().ClearParticles(*reinterpret_cast<Emitter*>(emitter));
            }
            continue;
        }
        for (unsigned char* emitter = At<unsigned char*>(emitters, 0x0);
             emitter != emitters;
             emitter = At<unsigned char*>(emitter, 0x0)) {
            unsigned char* const ring = emitter + 0x80;
            unsigned char* particle = At<unsigned char*>(ring, 0x0);
            if (particle == ring) continue;
            // 0x00508D39..0x00508D99: the cache follows the data pointer.
            void* const data0 = At<void*>(emitter, 0x7c);
            if (data0 != cached) {
                void* const data = xbox360_particles::EmitterAttributeBase(data0);
                xbox360_particles::RefreshEmitterCurves(data0);
                drag = At<float>(data, 0xa8);
                gravity = At<float>(data, 0x108);
                lifetime = At<float>(data, 0xbc);
                sizeCurve = static_cast<unsigned char*>(data0) + 0x60;
                colourCurve = static_cast<unsigned char*>(data0) + 0x20;
                frames = At<int>(data, 0x90);
                const int rate = At<unsigned char>(data, 0x94);
                animated = frames != 0;
                cached = data0;
                volatile float rateSlot = static_cast<float>(rate);
                animRate = rateSlot;
            }
            do {
                // 0x00508DA0: dead of age.
                if (static_cast<int>(reinterpret_cast<ParticlePrefix*>(particle)->life) <=
                    ticks) {
                    particle = RetireParticle<true>(self, emitter, particle);
                    continue;
                }
                // 0x00508DBA..0x00508E51: the UV frame.
                if (animated) {
                    const unsigned squared = static_cast<unsigned>(frames) *
                                             static_cast<unsigned>(frames);
                    const long double cells = squared;
                    volatile float lastSlot = static_cast<float>(
                        cells - Constant(NFS_AT(sharedUnitAndBaseInterface)));
                    const int advance = ::nfs::math::IntegerConversion::ToInt32(
                        Wide(animRate) * seconds / cells * Constant(NFS_AT(sharedFloat65535)));
                    unsigned frame =
                        reinterpret_cast<ParticlePrefix*>(particle)->uv_frame + advance;
                    if (frame + advance > 0xffffu) frame -= 0xffffu;
                    frame &= 0xffffu;
                    reinterpret_cast<ParticlePrefix*>(particle)->uv_first = 0u;
                    reinterpret_cast<ParticlePrefix*>(particle)->uv_last = 0xffffffffu;
                    const float last = lastSlot;
                    const int cell = ::nfs::math::IntegerConversion::ToInt32(
                        static_cast<long double>(static_cast<int>(frame)) *
                        Constant(NFS_AT(rdata_00899DDC)) * last);
                    ParticlePrefix::SelectUvCell(frames, cell,
                        &reinterpret_cast<ParticlePrefix*>(particle)->uv_first,
                        &reinterpret_cast<ParticlePrefix*>(particle)->uv_last);
                    reinterpret_cast<ParticlePrefix*>(particle)->uv_frame =
                        static_cast<unsigned short>(frame);
                }
                // 0x00508E55..0x00508EA3: copies of position, velocity and
                // acceleration.
                float position[3];
                ::nfs::CopyWords(position, particle + 0x50, 3);
                float velocity[3];
                velocity[0] = reinterpret_cast<ParticlePrefix*>(particle)->field_10;
                velocity[1] = reinterpret_cast<ParticlePrefix*>(particle)->field_14;
                velocity[2] = reinterpret_cast<ParticlePrefix*>(particle)->field_18;
                float accel[3];
                accel[0] = reinterpret_cast<ParticlePrefix*>(particle)->field_30;
                accel[1] = reinterpret_cast<ParticlePrefix*>(particle)->field_34;
                accel[2] = reinterpret_cast<ParticlePrefix*>(particle)->field_38;
                // 0x00508EAA..0x00508F19: drag, the factor clamped at -1.
                if (drag > Constant(NFS_AT(sharedFloatZero))) {
                    const long double speed = ::nfs::SquareRoot(
                        (Wide(velocity[0]) * velocity[0] +
                         Wide(reinterpret_cast<ParticlePrefix*>(particle)->field_18) *
                             reinterpret_cast<ParticlePrefix*>(particle)->field_18) +
                        Wide(reinterpret_cast<ParticlePrefix*>(particle)->field_14) *
                            reinterpret_cast<ParticlePrefix*>(particle)->field_14);
                    const long double loss = -(speed * drag * seconds);
                    volatile float factorSlot;
                    if (Constant(NFS_AT(earlySharedFloatNegativeOne)) > loss) {
                        factorSlot = -1.0f;
                    } else {
                        factorSlot = static_cast<float>(loss);
                    }
                    const float factor = factorSlot;
                    ::nfs::Named<ScaleAddFn>(&::nfs::math::MultiplyAdd3IntoFirst)(
                        velocity, velocity, velocity, factor);
                }
                // 0x00508F1B..0x00508F66: gravity on z, or the
                // acceleration when gravity is zero (or not a number).
                if (gravity < Constant(NFS_AT(sharedFloatZero)) ||
                    gravity > Constant(NFS_AT(sharedFloatZero))) {
                    volatile float fallSlot =
                        static_cast<float>(velocity[2] - Wide(gravity) * seconds);
                    velocity[2] = fallSlot;
                } else {
                    ::nfs::Named<ScaleAddFn>(&::nfs::math::MultiplyAdd3IntoFirst)(
                        velocity, velocity, accel, seconds);
                }
                ::nfs::Named<ScaleAddFn>(&::nfs::math::MultiplyAdd3IntoFirst)(
                    position, position, velocity, seconds);
                // 0x00508F83..0x00508FF3: written back; the age drops.
                ::nfs::CopyWords(particle + 0x50, position, 3);
                reinterpret_cast<ParticlePrefix*>(particle)->field_14 = velocity[1];
                reinterpret_cast<ParticlePrefix*>(particle)->field_10 = velocity[0];
                reinterpret_cast<ParticlePrefix*>(particle)->field_18 = velocity[2];
                reinterpret_cast<ParticlePrefix*>(particle)->field_30 = accel[0];
                reinterpret_cast<ParticlePrefix*>(particle)->field_34 = accel[1];
                reinterpret_cast<ParticlePrefix*>(particle)->field_38 = accel[2];
                reinterpret_cast<ParticlePrefix*>(particle)->life -=
                    static_cast<unsigned short>(ticks);
                // 0x00508FF7..0x00509039: t = 1 - age / (lifetime * 1024).
                const int age = reinterpret_cast<ParticlePrefix*>(particle)->life;
                const long double t =
                    Constant(NFS_AT(sharedUnitAndBaseInterface)) -
                    static_cast<long double>(age) /
                        (Wide(lifetime) * Constant(NFS_AT(sharedFloat1024)));
                const long double t2 = t * t;
                float powers[4];
                volatile float squareSlot = static_cast<float>(t2);
                volatile float cubeSlot = static_cast<float>(t2 * t);
                volatile float linearSlot = static_cast<float>(t);
                powers[3] = 1.0f;
                powers[0] = cubeSlot;
                powers[1] = squareSlot;
                powers[2] = linearSlot;
                float size[4];
                ::nfs::Named<TransformCurveFn>(&::nfs::math::TransformFourVector)(powers,
                                                             sizeCurve, size);
                reinterpret_cast<ParticlePrefix*>(particle)->size = size[0];
                // 0x00509045..0x005090B3: the spin, the jitter's parity
                // picks the sign.
                const int spinBase = ::nfs::math::IntegerConversion::ToInt32(
                    static_cast<long double>(
                        static_cast<int>(reinterpret_cast<ParticlePrefix*>(particle)->field_6e)) *
                    Constant(NFS_AT(sharedUnsignedByteNormalizationScale)) * Constant(NFS_AT(sharedFloat65535)));
                const int spinJitter = ::nfs::math::IntegerConversion::ToInt32(
                    static_cast<long double>(
                        static_cast<int>(reinterpret_cast<ParticlePrefix*>(particle)->field_6f)) *
                        Constant(NFS_AT(sharedUnsignedByteNormalizationScale)) * size[1] +
                    size[1]);
                const int spin = (spinBase & 1) != 0 ? spinBase - spinJitter
                                                     : spinBase + spinJitter;
                float colour[4];
                reinterpret_cast<ParticlePrefix*>(particle)->spin =
                    static_cast<unsigned short>(spin);
                ::nfs::Named<TransformCurveFn>(&::nfs::math::TransformFourVector)(
                    powers, colourCurve, colour);
                // 0x005090BC..0x005090F3: the colour times 255.
                volatile float red = colour[0] * Constant(NFS_AT(sharedUnsignedByteMaximum));
                volatile float green = colour[1] * Constant(NFS_AT(sharedUnsignedByteMaximum));
                volatile float blue = colour[2] * Constant(NFS_AT(sharedUnsignedByteMaximum));
                volatile float alpha = colour[3] * Constant(NFS_AT(sharedUnsignedByteMaximum));
                const unsigned r =
                    ClampColourChannel(::nfs::math::IntegerConversion::ToInt32(Wide(red)));
                const unsigned g =
                    ClampColourChannel(::nfs::math::IntegerConversion::ToInt32(Wide(green)));
                const unsigned b =
                    ClampColourChannel(::nfs::math::IntegerConversion::ToInt32(Wide(blue)));
                const unsigned a =
                    ClampColourChannel(::nfs::math::IntegerConversion::ToInt32(Wide(alpha)));
                reinterpret_cast<ParticlePrefix*>(particle)->colour =
                    (((a << 8 | r) << 8 | g) << 8) | b;
                // 0x00509190..0x005091AD: faded below the threshold.
                void* const data = xbox360_particles::EmitterAttributeBase(At<void*>(emitter, 0x7c));
                if (At<unsigned char>(data, 0x111) == 0 &&
                    a <= static_cast<unsigned>(static_cast<int>(
                             At<signed char>(data, 0x110)))) {
                    particle = RetireParticle<false>(self, emitter, particle);
                } else {
                    particle = At<unsigned char*>(particle, 0x0);
                }
            } while (particle != ring);
        }
    }
}

// 0x00508C30: thiscall, one float word, RET4.
void NFS_THISCALL UpdateParticles_508c30(void* self, float seconds) {
    static_cast<EmitterSystem*>(self)->UpdateParticles(seconds);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x00508c30, nfs::render::UpdateParticles_508c30);
NFS_DIAGNOSTIC_CODE(0x00508c30, nfs::render::UpdateParticles_508c30);
