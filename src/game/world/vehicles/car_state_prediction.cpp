#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"
#endif
#include "game/world/vehicles/car_state_record.h"
#include "game/math/calculation.h"
#include "game/math/vectors/vector_normalization.h"
#include <bit>
#include <cstdint>

namespace nfs::math {
void ComposeQuaternions(const float*, const float*, float*);
void MakeTurnAboutSecondAxis(float*, float);
void BlendTurns(const void*, const void*, void*, float);
}

namespace nfs::world {
namespace {
float Zero() {
#if defined(__x86_64__)
    return 0.0f;
#else
    return *::nfs::OpaqueAt<float>(NFS_AT_INT(sharedFloatZero));
#endif
}
float BlendWindowScale() {
#if defined(__x86_64__)
    return 1.5f;
#else
    return *::nfs::OpaqueAt<float>(NFS_AT_INT(rdata_008B2BD4));
#endif
}
float MaximumBlendWindow() {
#if defined(__x86_64__)
    return std::bit_cast<float>(0x3e4ccccdu);
#else
    return *::nfs::OpaqueAt<float>(NFS_AT_INT(sharedFloat0p2));
#endif
}
float MinimumBlendWindow() {
#if defined(__x86_64__)
    return std::bit_cast<float>(0x3d99999au);
#else
    return *::nfs::OpaqueAt<float>(NFS_AT_INT(rdata_008B2BD8));
#endif
}
float One() {
#if defined(__x86_64__)
    return 1.0f;
#else
    return *::nfs::OpaqueAt<float>(NFS_AT_INT(sharedUnitAndBaseInterface));
#endif
}
float MaximumStep() {
#if defined(__x86_64__)
    return std::bit_cast<float>(0x3c888889u);
#else
    return *::nfs::OpaqueAt<float>(NFS_AT_INT(sharedFloatOneSixtieth));
#endif
}
float MinimumStep() {
#if defined(__x86_64__)
    return std::bit_cast<float>(0xbc888889u);
#else
    return *::nfs::OpaqueAt<float>(NFS_AT_INT(rdata_008B4B30));
#endif
}
float Half() {
#if defined(__x86_64__)
    return 0.5f;
#else
    return *::nfs::OpaqueAt<float>(NFS_AT_INT(sharedGeneralHalf));
#endif
}
float TurnsPerRadian() {
#if defined(__x86_64__)
    return std::bit_cast<float>(0x3e22f983u);
#else
    return *::nfs::OpaqueAt<float>(NFS_AT_INT(sharedTurnsPerRadian));
#endif
}
float Three() {
#if defined(__x86_64__)
    return 3.0f;
#else
    return *::nfs::OpaqueAt<float>(NFS_AT_INT(sharedFloat3));
#endif
}

// Preserve native forward REP MOVSD, including partial-overlap behavior.
void CopyDwords(void* destination, const void* source, unsigned count) {
#if defined(__i386__)
    __asm__ __volatile__("rep movsl"
                         : "+D"(destination), "+S"(source), "+c"(count)
                         :
                         : "memory");
#else
    auto* out = static_cast<volatile std::uint32_t*>(destination);
    auto* in = static_cast<const volatile std::uint32_t*>(source);
    for (unsigned i = 0; i < count; ++i) out[i] = in[i];
#endif
}
} // namespace

// 733EC0: native4, thiscall0/RET0, void. flags73 is deliberately untouched.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL CarStateRecord::Initialize(CarStateRecord* record) {
    record->position[0] = 0.0f;
    record->position[1] = 0.0f;
    record->position[2] = 0.0f;
    record->velocity[0] = 0.0f;
    record->velocity[1] = 0.0f;
    record->velocity[2] = 0.0f;
    record->acceleration[0] = 0.0f;
    record->acceleration[1] = 0.0f;
    record->acceleration[2] = 0.0f;
    record->orientation[0] = 0.0f;
    record->orientation[1] = 0.0f;
    record->orientation[2] = 0.0f;
    record->orientation[3] = 1.0f;
    record->unk_40[0] = 0.0f;
    record->unk_40[1] = 0.0f;
    record->unk_40[2] = 0.0f;
    record->unk_40[3] = 1.0f;
    record->unk_50[0] = 0.0f;
    record->unk_50[1] = 0.0f;
    record->unk_50[2] = 0.0f;
    record->unk_50[3] = 1.0f;
    record->unk_0c = 0.0f;
    record->unk_1c = 0.0f;
    record->unk_2c = 0.0f;
    record->unk_60 = 0.0f;
    record->unk_72 = 1;
    record->blendRate = -1.0f;
    record->blendProgress = 1.0f;
    record->stampBits = 0;
    record->unk_70 = 0;
    record->unk_71 = 0;
}

void CarStateRecord::PrepareBlendRate(float target) {
    return ::nfs::math::WithPrecision([&]<class Real>() -> void {
        if (blendRate < Zero()) {
            const Real gap =
                (Real(target) - time) * BlendWindowScale();
            const float held = static_cast<float>(gap);

            Real chosen;
            if (!(gap < MaximumBlendWindow())) {
                chosen = MaximumBlendWindow();
            } else {
                chosen = held;
                if (MinimumBlendWindow() > held) {
                    chosen = MinimumBlendWindow();
                }
            }
            blendRate =
                static_cast<float>(Real(One()) / chosen);
        }
    });
}

// 740A30: native4, thiscall1/RET4. Target and every selected step are float.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL CarStateRecord::AdvanceTo(CarStateRecord* record, float target) {
    return ::nfs::math::WithPrecision([&]<class Real>() -> void {
        record->PrepareBlendRate(target);

        if (target == record->time) {
            return;
        }

        do {
            const Real remaining = Real(target) - record->time;
            const float bounded = static_cast<float>(remaining);

            float step;
            if (!(remaining < MaximumStep())) {
                step = MaximumStep();
            } else if (MinimumStep() > bounded) {
                // The literal the original stores, not a named constant.
                unsigned literal = 0xbc888889u;
                __asm__("" : "+r"(literal));
                step = __builtin_bit_cast(float, literal);
            } else {
                step = bounded;
            }

            record->IntegrateStep(step);
        } while (target != record->time);
    });
}

void CarStateRecord::IntegrateStep(float step) {
    return ::nfs::math::WithPrecision([&]<class Real>() -> void {
        float* const accelerationVector = acceleration;
        float* const orientationVector = orientation;
        float* const fourth = unk_40;
        velocity[0] = static_cast<float>(
            Real(step) * accelerationVector[0] + velocity[0]);
        velocity[1] = static_cast<float>(
            Real(step) * accelerationVector[1] + velocity[1]);
        velocity[2] = static_cast<float>(
            Real(step) * accelerationVector[2] + velocity[2]);

        const bool sleeping = unk_70 != 0;

        position[0] = static_cast<float>(
            Real(step) * velocity[0] + position[0]);
        position[1] = static_cast<float>(
            Real(step) * velocity[1] + position[1]);
        position[2] = static_cast<float>(
            Real(step) * velocity[2] + position[2]);

        if (!sleeping) {
            fourth[0] = static_cast<float>(Real(step) * unk_50[0] +
                                           fourth[0]);
            fourth[1] = static_cast<float>(Real(step) * unk_50[1] +
                                           fourth[1]);
            fourth[2] = static_cast<float>(Real(step) * unk_50[2] +
                                           fourth[2]);
            fourth[3] = static_cast<float>(Real(step) * unk_50[3] +
                                           fourth[3]);
        }

        float spin[4];
        ::nfs::math::ComposeQuaternions(orientationVector, fourth, spin);

        const Real half = Real(step) * Half();
        orientationVector[0] =
            static_cast<float>(Real(spin[0]) * half + orientationVector[0]);
        orientationVector[1] =
            static_cast<float>(Real(spin[1]) * half + orientationVector[1]);
        orientationVector[2] =
            static_cast<float>(Real(spin[2]) * half + orientationVector[2]);
        orientationVector[3] =
            static_cast<float>(Real(spin[3]) * half + orientationVector[3]);
        ::nfs::sweep21::NormaliseFourInPlace(orientationVector);

        float turn[16];
        ::nfs::math::MakeTurnAboutSecondAxis(
            turn, static_cast<float>(Real(step) * unk_40[1] *
                                     TurnsPerRadian()));

        float source[3];
        source[2] = accelerationVector[2];
        source[1] = accelerationVector[1];
        source[0] = accelerationVector[0];

        accelerationVector[0] = static_cast<float>(
            Real(turn[8]) * source[2] + Real(turn[4]) * source[1] +
            Real(turn[0]) * source[0]);
        accelerationVector[1] = static_cast<float>(
            Real(turn[9]) * source[2] + Real(turn[5]) * source[1] +
            Real(turn[1]) * source[0]);
        accelerationVector[2] = static_cast<float>(
            Real(turn[10]) * source[2] + Real(turn[6]) * source[1] +
            Real(turn[2]) * source[0]);

        time =
            static_cast<float>(Real(step) + time);
    });
}

// 7349B0: native4, thiscall2/RET8, bool AL. Wide progress decides completion.
__attribute__((force_align_arg_pointer))
bool NFS_THISCALL CarStateRecord::BlendInto(CarStateRecord* source,
    CarStateRecord* destination, float step) {
    return ::nfs::math::WithPrecision([&]<class Real>() -> bool {
        if (source->blendRate < Zero()) {
            source->unk_64 = 0x41555555u;
        }

        const Real position =
            Real(step) * source->blendRate + source->blendProgress;
        const bool complete = !(position < One());
        source->blendProgress = static_cast<float>(position);
        if (complete) {
            CopyDwords(destination, source, 0x1d);
            return true;
        }

        const float weight = static_cast<float>(
            One() -
            (Three() - (position + position)) * position * position);

        source->BlendComponentsInto(destination, weight);
        return false;
    });
}

void CarStateRecord::BlendComponentsInto(CarStateRecord* destination, float weight) {
    return ::nfs::math::WithPrecision([&]<class Real>() -> void {
        destination->position[0] = Real(destination->position[0]) - position[0];
        destination->position[1] = Real(destination->position[1]) - position[1];
        destination->position[2] = Real(destination->position[2]) - position[2];
        destination->position[0] =
            Real(weight) * destination->position[0] + position[0];
        destination->position[1] =
            Real(weight) * destination->position[1] + position[1];
        destination->position[2] =
            Real(weight) * destination->position[2] + position[2];

        destination->velocity[0] = Real(destination->velocity[0]) - velocity[0];
        destination->velocity[1] = Real(destination->velocity[1]) - velocity[1];
        destination->velocity[2] = Real(destination->velocity[2]) - velocity[2];
        destination->velocity[0] =
            Real(weight) * destination->velocity[0] + velocity[0];
        destination->velocity[1] =
            Real(weight) * destination->velocity[1] + velocity[1];
        destination->velocity[2] =
            Real(weight) * destination->velocity[2] + velocity[2];

        // The turn at +0x30 is mixed in place: the record is both the second
        // operand and the result, which is the original's own aliasing.
        ::nfs::math::BlendTurns(orientation,
                                destination->orientation,
                                destination->orientation,
                                weight);

        destination->unk_40[0] = Real(destination->unk_40[0]) - unk_40[0];
        destination->unk_40[1] = Real(destination->unk_40[1]) - unk_40[1];
        destination->unk_40[2] = Real(destination->unk_40[2]) - unk_40[2];
        destination->unk_40[0] =
            Real(weight) * destination->unk_40[0] + unk_40[0];
        destination->unk_40[1] =
            Real(weight) * destination->unk_40[1] + unk_40[1];
        destination->unk_40[2] =
            Real(weight) * destination->unk_40[2] + unk_40[2];

        destination->unk_0c =
            (Real(destination->unk_0c) - unk_0c) * weight +
            unk_0c;
        destination->unk_1c =
            (Real(destination->unk_1c) - unk_1c) * weight +
            unk_1c;
        destination->unk_2c =
            (Real(destination->unk_2c) - unk_2c) * weight +
            unk_2c;
        destination->unk_60 =
            (Real(destination->unk_60) - unk_60) * weight +
            unk_60;

        destination->unk_72 = unk_72;
        destination->unk_71 = unk_71;
    });
}

} // namespace nfs::world

#if defined(__i386__)
NFS_BIND_CODE(0x00733ec0, nfs::world::CarStateRecord::Initialize);
NFS_DIAGNOSTIC_CODE(0x00733ec0, nfs::world::CarStateRecord::Initialize);
NFS_BIND_CODE(0x00740a30, nfs::world::CarStateRecord::AdvanceTo);
NFS_DIAGNOSTIC_CODE(0x00740a30, nfs::world::CarStateRecord::AdvanceTo);
NFS_BIND_CODE(0x007349b0, nfs::world::CarStateRecord::BlendInto);
NFS_DIAGNOSTIC_CODE(0x007349b0, nfs::world::CarStateRecord::BlendInto);

#endif
