#include "game/render/particles/xbox360_particles.h"
#include "core/original_data/shared/audio_frontend_mixed_scalars.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/render/particles/emittersystem.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/render/particles/particle.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/render/particles/emitter.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
float* MultiplyAdd3IntoFirst(float* result, const float* base, const float* direction, float amount);
long double RandomScaled(float scale);
long double RandomScaledFrom_45d9e0(float scale, unsigned* state);
void* eMulVector(void* result, const void* matrix, const void* vector);
}  // namespace nfs::math
namespace nfs::render {
void NFS_THISCALL Emitter_GetConeVelocity(void* self, float* outX, float* outY, float* outZ, unsigned* generator);
void NFS_THISCALL Emitter_GetDiscVelocity(void* self, float* outX, float* outY, float* outZ, unsigned* generator);
}  // namespace nfs::render



// Emitter, zEcstasy.obj: how many particles an emitter lets out this frame
// and the starting state of each (0x00509B30, called from EmitterGroup::
// Update at 0x0050AF90).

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

// One `fstp DWORD` of the original: the value rounded to float in memory.
inline float Round(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

}  // namespace

// 0x0045D9E0, bRandom: cdecl (range, seed*), the number in st(0).
using Spawn509b30RandomFn = long double(float range, unsigned* seed);
// 0x0045DA70, bRandom on the global seed: cdecl (range), st(0).
using Spawn509b30RandomGlobalFn = long double(float range);
// 0x004FE930 / 0x004FEA70, Emitter::GetDiscVelocity / GetConeVelocity:
// thiscall (x*, y*, z*, seed*), ret 0x10.
using Spawn509b30DirectionFn = void NFS_THISCALL(void* self, float* x,
                                                 float* y, float* z,
                                                 unsigned* seed);
// 0x006BD920, eMulVector: cdecl (result, matrix, vector), answers result
// (not read here).
using Spawn509b30MulVectorFn = void*(void* result, const void* matrix,
                                     const void* vector);
// 0x0045F640, bScaleAdd: cdecl (result, base, direction, amount).
using Spawn509b30ScaleAddFn = float*(float* result, const float* base,
                                     const float* direction, float amount);
// 0x00509710, EmitterSystem::GetNewParticle: thiscall (emitter), ret 4,
// the particle or null in eax.
// 0x004FE7A0, Emitter::GetInitialParticleColorAndSize: ret 0xC with three
// words (size curve, colour curve, particle); ecx is written before any
// read there, so stdcall.

namespace {

inline long double Random509b30(float range, unsigned* seed) {
    return ::nfs::Named<Spawn509b30RandomFn>(&::nfs::math::RandomScaledFrom_45d9e0)(range, seed);
}

}  // namespace

// 0x00509B30, 2754 bytes. Emitter::SpawnParticles (a, b): nothing unless
// b lies in (0, [this+0x74]] and not below [this+0x70] (a b that is not a
// number passes). The emitter data D = [[this+0x7C]+8] gives, per field
// pair, a base and a spread; the number to emit is
// trunc(b*D[c4]*(1-D[c0]) * m) with m = a, or D's life base when the
// emitter neither spreads (D+b8 and D+cc both zero) and is forced (bit 0
// or bit 22 of +0x18); a zero count accumulates the fraction in +0x10 and
// takes one particle once it passes 1. Each particle gets a velocity (a
// direction from 0x004FE930/0x004FEA70 times a random speed, or boxes of
// random numbers), an acceleration, a position in the box D+80/D+60 moved
// through the emitter's matrix at +0x20, a life capped at 60, a rotation,
// a fade and a UV cell, and is taken from the system at 0x009166C0 (no
// more than 0x400 unless [0x0091606C] is set). The random seed lives at
// +0x14 and is written back at the end. Thiscall, `ret 8`.
void Emitter::SpawnParticles(float seconds, float intensity) {
    Emitter* const self = this;
    Emitter* const emitter = this;
    // Read from their slots on every pass, as the original does; plain
    // locals let GCC unswitch the loop into copies of every call.
    volatile unsigned char unlimited =
        EmitterCinematicActive();  // [esp+0x2c]
    if (intensity <= Constant(NFS_AT(sharedFloatZero)) || intensity > At<float>(self, 0x74) ||
        intensity < At<float>(self, 0x70)) {
        return;
    }
    unsigned seed = At<unsigned>(self, 0x14);
    unsigned char* const data0 = At<unsigned char*>(self, 0x7c);
    unsigned char* const data = static_cast<unsigned char*>(xbox360_particles::EmitterAttributeBase(data0));
    xbox360_particles::RefreshEmitterCurves(data0);

    // 0x00509B80..0x00509D84: the fields of D.
    const long double turnWide =
        Wide(At<float>(data, 0xa4)) * Constant(NFS_AT(sharedAngleUnitsPerDegree));
    const float turnRange = Round(turnWide);                        // 0x70
    const float turnBase = Round(turnWide * Constant(NFS_AT(sharedFloatNegativeHalf)));  // 0x128
    const long double burst = Wide(intensity) * At<float>(data, 0xc4);
    const float spreadA = At<float>(data, 0xb8);
    const float spreadB = At<float>(data, 0xcc);                     // 0x1c
    volatile unsigned turnFlag = At<unsigned>(data, 0xfc);           // 0xf4
    volatile unsigned discFlag = At<unsigned>(data, 0x10c);          // 0x108
    float centre[4];                                                 // 0xc0
    centre[0] = At<float>(data, 0x0);
    centre[1] = At<float>(data, 0x4);
    centre[2] = At<float>(data, 0x8);
    centre[3] = At<float>(data, 0xc);
    float velSpread[4];                                              // 0x7c
    velSpread[0] = At<float>(data, 0x30);
    velSpread[1] = At<float>(data, 0x34);
    velSpread[2] = At<float>(data, 0x38);
    velSpread[3] = At<float>(data, 0x3c);
    float accCentre[4];                                              // 0xd0
    accCentre[0] = At<float>(data, 0x70);
    accCentre[1] = At<float>(data, 0x74);
    accCentre[2] = At<float>(data, 0x78);
    accCentre[3] = At<float>(data, 0x7c);
    float accSpread[4];                                              // 0x5c
    accSpread[0] = At<float>(data, 0x10);
    accSpread[1] = At<float>(data, 0x14);
    accSpread[2] = At<float>(data, 0x18);
    accSpread[3] = At<float>(data, 0x1c);
    float boxCentre[4];                                              // 0x130
    boxCentre[0] = At<float>(data, 0x80);
    boxCentre[1] = At<float>(data, 0x84);
    boxCentre[2] = At<float>(data, 0x88);
    boxCentre[3] = At<float>(data, 0x8c);
    float boxSize[4];                                                // 0xb0
    boxSize[0] = At<float>(data, 0x60);
    boxSize[1] = At<float>(data, 0x64);
    boxSize[2] = At<float>(data, 0x68);
    boxSize[3] = At<float>(data, 0x6c);
    volatile unsigned char noPush = At<unsigned>(data, 0xe0) != 0;   // 0x2d
    const float fadeSpread = At<float>(data, 0xdc);                  // 0xf8
    void* const sizeCurve = data0 + 0x60;                            // 0x10c
    void* const colourCurve = data0 + 0x20;                          // 0xf0
    volatile unsigned char animated = At<int>(data, 0x90) != 0;      // 0x27
    volatile unsigned char randomCell =
        At<unsigned char>(data, 0x95) != 0;                          // 0x26
    volatile unsigned char boxed = At<unsigned char>(data, 0x114);   // 0x2f
    const bool forced = (At<unsigned char>(self, 0x18) & 0x1u) != 0 ||
                        (At<unsigned>(self, 0x18) & 0x400000u) != 0;

    // 0x00509D8C..0x00509DCE: does the emitter spread (cl). The second
    // test at 0x00509DD0..0x00509E1A (D+d8, D+d0) only routes the branches
    // at 0x00509E66..0x00509E80 and never changes where they end.
    const bool spreads = spreadA > Constant(NFS_AT(sharedFloatZero)) ||
                         spreadA < Constant(NFS_AT(sharedFloatZero)) ||
                         spreadB > Constant(NFS_AT(sharedFloatZero)) ||
                         spreadB < Constant(NFS_AT(sharedFloatZero));

    // 0x00509E1C..0x00509E62: spreads and the bases below them.
    const float lifeSpread = Round(
        Wide(At<float>(data, 0xe8)) * At<float>(data, 0xbc));        // 0x8c
    const float pushSpread = Round(
        Wide(At<float>(data, 0x104)) * At<float>(data, 0xec));       // 0x74
    const float speedSpread = Round(
        Wide(At<float>(data, 0x100)) * At<float>(data, 0xf0));       // 0x54
    const long double rate = burst - Wide(At<float>(data, 0xc0)) * burst;
    const float lifeBase =
        Round(Wide(At<float>(data, 0xbc)) - lifeSpread);             // 0x48
    const float pushBase =
        Round(Wide(At<float>(data, 0xec)) - pushSpread);             // 0x4c
    const float speedBase =
        Round(Wide(At<float>(data, 0xf0)) - speedSpread);            // 0x44

    // 0x00509E66..0x00509EB7: how many this frame.
    const float per = (!spreads && forced) ? lifeBase : seconds;
    const long double wanted = rate * per;
    int count = ::nfs::math::IntegerConversion::ToInt32(wanted);
    if (count == 0) {
        const long double carried = wanted + At<float>(self, 0x10);
        At<float>(self, 0x10) = Round(carried);
        if (carried > Constant(NFS_AT(sharedUnitAndBaseInterface))) {
            At<float>(self, 0x10) =
                Round(carried - Constant(NFS_AT(sharedUnitAndBaseInterface)));
            count = 1;
        }
    }

    if (count > 0) {
        // 0x00509EC1..0x00509EFA: half the box.
        const float halfX = Round(Wide(boxSize[0]) * Constant(NFS_AT(sharedGeneralHalf)));
        const float halfY = Round(Wide(boxSize[1]) * Constant(NFS_AT(sharedGeneralHalf)));
        const float halfZ = Round(Wide(boxSize[2]) * Constant(NFS_AT(sharedGeneralHalf)));
        do {
            float velocity[3] = {0.0f, 0.0f, 0.0f};                  // 0x30
            float accel[3] = {0.0f, 0.0f, 0.0f};                     // 0x90
            const float speed = Round(Random509b30(speedSpread, &seed) +
                                      speedBase);                   // 0x20
            if (speedBase > Constant(NFS_AT(sharedFloatZero)) ||
                speedBase < Constant(NFS_AT(sharedFloatZero))) {
                // 0x0050A1ED..0x0050A25F: a direction times the speed.
                float direction[3];
                if (discFlag != 0) {
                    ::nfs::Named<Spawn509b30DirectionFn>(&::nfs::render::Emitter_GetDiscVelocity)(
                        self, &direction[0], &direction[1], &direction[2],
                        &seed);
                } else {
                    ::nfs::Named<Spawn509b30DirectionFn>(&::nfs::render::Emitter_GetConeVelocity)(
                        self, &direction[0], &direction[1], &direction[2],
                        &seed);
                }
                velocity[0] = Round(Wide(direction[0]) * speed);
                velocity[1] = Round(Wide(direction[1]) * speed);
                velocity[2] = Round(Wide(direction[2]) * speed);
            } else if (boxed != 0) {
                // 0x00509F97..0x0050A067: centre plus a random number.
                const float r38 = Round(Random509b30(velSpread[2], &seed));
                const float r34 = Round(Random509b30(velSpread[1], &seed));
                const float r30 = Round(Random509b30(velSpread[0], &seed));
                const float r18 = Round(Random509b30(accSpread[2], &seed));
                const float r14 = Round(Random509b30(accSpread[1], &seed));
                const long double r10 = Random509b30(accSpread[0], &seed);
                velocity[0] = Round(Wide(r30) + centre[0]);
                velocity[1] = Round(Wide(r34) + centre[1]);
                velocity[2] = Round(Wide(r38) + centre[2]);
                accel[0] = Round(r10 + accCentre[0]);
                accel[1] = Round(Wide(r14) + accCentre[1]);
                accel[2] = Round(Wide(r18) + accCentre[2]);
            } else {
                // 0x0050A073..0x0050A1E4: centre -/+ the spread along the
                // emitter's three axes (+0x40, +0x30, +0x20).
                long double r = Random509b30(velSpread[2], &seed);
                long double along =
                    (r + r) + (Wide(centre[2]) - velSpread[2]);
                velocity[0] = Round(along * At<float>(self, 0x40));
                velocity[1] = Round(along * At<float>(self, 0x44));
                velocity[2] = Round(along * At<float>(self, 0x48));
                r = Random509b30(velSpread[1], &seed);
                along = (r + r) + (Wide(centre[1]) - velSpread[1]);
                long double first = along * At<float>(self, 0x30);
                float second = Round(along * At<float>(self, 0x34));
                float third = Round(along * At<float>(self, 0x38));
                velocity[0] = Round(first + velocity[0]);
                velocity[1] = Round(Wide(second) + velocity[1]);
                velocity[2] = Round(Wide(third) + velocity[2]);
                r = Random509b30(velSpread[0], &seed);
                along = (r + r) + (Wide(centre[0]) - velSpread[0]);
                first = along * At<float>(self, 0x20);
                second = Round(along * At<float>(self, 0x24));
                third = Round(along * At<float>(self, 0x28));
                velocity[0] = Round(first + velocity[0]);
                velocity[1] = Round(Wide(second) + velocity[1]);
                velocity[2] = Round(Wide(third) + velocity[2]);
                r = Random509b30(accSpread[0], &seed);
                accel[0] =
                    Round((r + r) + (Wide(accCentre[0]) - accSpread[0]));
                r = Random509b30(accSpread[1], &seed);
                accel[1] =
                    Round((r + r) + (Wide(accCentre[1]) - accSpread[1]));
                r = Random509b30(accSpread[2], &seed);
                accel[2] =
                    Round((r + r) + (Wide(accCentre[2]) - accSpread[2]));
            }
            // 0x0050A263..0x0050A2F2: the place, through the matrix.
            float place[4];                                          // 0xe0
            place[0] = Round((Random509b30(boxSize[0], &seed) - halfX) +
                             boxCentre[0]);
            place[1] = Round((Random509b30(boxSize[1], &seed) - halfY) +
                             boxCentre[1]);
            place[2] = Round((Random509b30(boxSize[2], &seed) - halfZ) +
                             boxCentre[2]);
            place[3] = 1.0f;
            ::nfs::Named<Spawn509b30MulVectorFn>(&::nfs::math::eMulVector)(
                place, reinterpret_cast<unsigned char*>(self) + 0x20, place);
            float life = Round(Random509b30(lifeSpread, &seed) +
                               lifeBase);                            // 0x1c
            const float turn = Round(Random509b30(turnRange, &seed) +
                                     turnBase);                      // 0x28
            // 0x0050A331..0x0050A3BD: the push along +0x60, clamped to
            // 0..1.
            if (pushBase != Constant(NFS_AT(sharedFloatZero))) {
                const long double push =
                    Random509b30(pushSpread, &seed) + pushBase;
                volatile float pushSlot = static_cast<float>(push);
                float factor;                                        // 0xac
                if (push > Constant(NFS_AT(sharedFloatZero))) {
                    const float rounded = pushSlot;
                    if (Constant(NFS_AT(sharedUnitAndBaseInterface)) < rounded) {
                        factor = 1.0f;
                    } else {
                        factor = rounded;
                    }
                } else {
                    factor = Constant(NFS_AT(sharedFloatZero));
                }
                if (noPush == 0) {
                    ::nfs::Named<Spawn509b30ScaleAddFn>(&::nfs::math::MultiplyAdd3IntoFirst)(
                        velocity, velocity,
                        reinterpret_cast<const float*>(
                            reinterpret_cast<unsigned char*>(self) + 0x60),
                        factor);
                }
            }
            // 0x0050A3C0..0x0050A408: the angle, even, and its byte.
            const unsigned angle =
                static_cast<unsigned>(::nfs::math::IntegerConversion::ToInt32(
                    Wide(turn))) & 0xfffeu;
            const unsigned char spin = static_cast<unsigned char>(
                ::nfs::math::IntegerConversion::ToInt32(
                    static_cast<long double>(static_cast<int>(angle)) *
                    Constant(NFS_AT(rdata_00899DDC)) * Constant(NFS_AT(sharedUnsignedByteMaximum))));
            unsigned turned = angle;
            if (turnFlag != 0) turned |= seed & 0x1u;
            // 0x0050A40A..0x0050A41B: life no longer than 60.
            if (life > Constant(NFS_AT(sharedNumeric60))) life = 60.0f;
            // 0x0050A423..0x0050A44A: a particle from the system.
            if (unlimited == 0 && EmitterSystem::Current().field_0 >= 0x400) {
                continue;
            }
            unsigned char* const particle = reinterpret_cast<unsigned char*>(
                EmitterSystem::Current().AllocateParticle(*static_cast<Emitter*>(self)));
            if (particle == nullptr) continue;
            emitter->field_1c += 1;
            reinterpret_cast<ParticlePrefix*>(particle)->field_50 = place[0];
            reinterpret_cast<ParticlePrefix*>(particle)->field_54 = place[1];
            reinterpret_cast<ParticlePrefix*>(particle)->field_58 = place[2];
            reinterpret_cast<ParticlePrefix*>(particle)->field_14 = velocity[1];
            reinterpret_cast<ParticlePrefix*>(particle)->field_10 = velocity[0];
            reinterpret_cast<ParticlePrefix*>(particle)->field_18 = velocity[2];
            reinterpret_cast<ParticlePrefix*>(particle)->field_30 = accel[0];
            reinterpret_cast<ParticlePrefix*>(particle)->field_34 = accel[1];
            reinterpret_cast<ParticlePrefix*>(particle)->field_38 = accel[2];
            reinterpret_cast<ParticlePrefix*>(particle)->life = static_cast<unsigned short>(
                ::nfs::math::IntegerConversion::ToInt32(Wide(life) *
                                            Constant(NFS_AT(sharedFloat1024))));
            reinterpret_cast<ParticlePrefix*>(particle)->field_6e = spin;
            reinterpret_cast<ParticlePrefix*>(particle)->spin =
                static_cast<unsigned short>(turned);
            // 0x0050A4C2..0x0050A517: the fade, clamped to 0..1, times 255.
            const long double fade = Random509b30(fadeSpread, &seed);
            volatile float fadeSlot = static_cast<float>(fade);
            float level;
            if (fade > Constant(NFS_AT(sharedFloatZero))) {
                const float rounded = fadeSlot;
                if (Constant(NFS_AT(sharedUnitAndBaseInterface)) < rounded) {
                    level = Constant(NFS_AT(sharedUnitAndBaseInterface));
                } else {
                    level = rounded;
                }
            } else {
                level = Constant(NFS_AT(sharedFloatZero));
            }
            reinterpret_cast<ParticlePrefix*>(particle)->field_6f = static_cast<unsigned char>(
                ::nfs::math::IntegerConversion::ToInt32(Wide(level) *
                                            Constant(NFS_AT(sharedUnsignedByteMaximum))));
            // 0x0050A51A..0x0050A5A4: the UV cell, random when D+95 says
            // so, else the first.
            unsigned uvFirst = 0u;                                   // 0x20
            unsigned uvLast = 0xffffffffu;                           // 0x58
            if (animated != 0) {
                const unsigned side = At<unsigned>(data, 0x90);
                const float cells = Round(
                    static_cast<long double>(static_cast<int>(side * side)) -
                    Constant(NFS_AT(sharedUnitAndBaseInterface)));
                long double pick = Constant(NFS_AT(sharedFloatZero));
                if (randomCell != 0) {
                    pick = ::nfs::Named<Spawn509b30RandomGlobalFn>(&::nfs::math::RandomScaled)(
                        cells);
                }
                reinterpret_cast<ParticlePrefix*>(particle)->uv_frame =
                    static_cast<unsigned short>(::nfs::math::IntegerConversion::ToInt32(
                        pick / cells * Constant(NFS_AT(sharedFloat65535))));
                const int cell = ::nfs::math::IntegerConversion::ToInt32(pick);
                ParticlePrefix::SelectUvCell(
                    At<int>(data, 0x90), cell, &uvFirst, &uvLast);
            }
            reinterpret_cast<ParticlePrefix*>(particle)->uv_first = uvFirst;
            reinterpret_cast<ParticlePrefix*>(particle)->uv_last = uvLast;
            Emitter::InitializeParticleAppearance(sizeCurve, colourCurve,
                reinterpret_cast<ParticlePrefix*>(particle));
        } while (--count != 0);
    }
    xbox360_particles::QueueEmitter(*this);
    At<unsigned>(self, 0x14) = seed;
}

void NFS_THISCALL SpawnParticles_509b30(void* self, float seconds, float intensity) {
    static_cast<Emitter*>(self)->SpawnParticles(seconds, intensity);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x00509b30, nfs::render::SpawnParticles_509b30);
NFS_DIAGNOSTIC_CODE(0x00509b30, nfs::render::SpawnParticles_509b30);
