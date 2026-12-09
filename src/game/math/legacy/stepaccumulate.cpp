// 0x0048A910 -- walk a span in a given number of equal steps and add up what
// each step contributes. Thiscall, two words on the stack (`ret 0x8`): the
// thing the span is sampled from and how many steps to take. The answer is a
// flag: false when nothing was done, true when the object was added to.
//
// The object carries two running vectors, one at +0x98 and one at +0xA4. Both
// are copied into the frame at entry, both are carried through the walk, and
// the totals are added back to the object at the end -- the object itself is
// not touched until then, which is why a walk that stops at once leaves it
// alone and answers false.
//
// Each step does the same thing: cross the +0xA4 vector with the sampled one,
// add the +0x98 vector to the cross, scale by the object's +0xD0 and take the
// length of that. A length of exactly zero ends the walk. The first step also
// publishes the scaled vector at +0xF0 and the scaled sum at +0xD8; every
// later step asks 0x00486DA0 for the pair of contributions at a fraction of
// the way along -- the fraction being the step number over the step count --
// and adds that pair both into the carried vectors and into the totals.
//
// Two of the original's stores are `fst` rather than `fstp`, and they are the
// reason for the slots below. The scaled third component is rounded into the
// frame and then multiplied by what stayed wide on the register stack, so the
// squared length is not a square of one value; and the scaled second
// component is rounded for the frame while the first stays wide into the
// fraction below it. Written with one variable each, both would come out on
// the wrong side of the last bit.
//
// The block 0x00486EC0 fills and 0x00486DA0 reads has no name here; its size
// is taken from the frame, which leaves it 0x40 bytes between that slot and
// the top of the locals.

#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
}  // namespace nfs::world



namespace nfs::stepaccum {
namespace {

struct Vec {
    float x;
    float y;
    float z;
};

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Every store the original makes is a store into a four-byte slot; naming the
// type is not enough to make GCC do it, so each one goes through a slot.
float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

using SampleFn = void NFS_THISCALL(void*, void*, Vec*);
using PrepareFn = void NFS_THISCALL(void*, const Vec*, void*);
using StepFn = void NFS_THISCALL(void*, const Vec*, const Vec*, void*, Vec*,
                                 Vec*);
using RootFn = long double(float);

}  // namespace

bool NFS_THISCALL AccumulateSteps_48a910(void* self, void* source,
                                         int steps) {
    Vec sampled = {0.0f, 0.0f, 0.0f};
    ::nfs::CodeAt<SampleFn>(0x00486e30u)(self, source, &sampled);

    unsigned char state[0x40];
    ::nfs::CodeAt<PrepareFn>(0x00486ec0u)(self, &sampled, state);

    Vec* const spin = &At<Vec>(self, 0xa4u);
    Vec carriedSpin = *spin;
    Vec* const drift = &At<Vec>(self, 0x98u);
    Vec carriedDrift = *drift;
    const float scale = At<float>(self, 0xd0u);

    Vec driftTotal = {0.0f, 0.0f, 0.0f};
    Vec spinTotal = {0.0f, 0.0f, 0.0f};

    int index = 0;
    if (steps <= 0) {
        return false;
    }

    for (;;) {
        const float crossX = Narrow(
            static_cast<long double>(sampled.z) * carriedSpin.y -
            static_cast<long double>(sampled.y) * carriedSpin.z);
        const float crossY = Narrow(
            static_cast<long double>(carriedSpin.z) * sampled.x -
            static_cast<long double>(sampled.z) * carriedSpin.x);
        const float crossZ = Narrow(
            static_cast<long double>(sampled.y) * carriedSpin.x -
            static_cast<long double>(carriedSpin.y) * sampled.x);

        const float sumX =
            Narrow(static_cast<long double>(crossX) + carriedDrift.x);
        const float sumY =
            Narrow(static_cast<long double>(crossY) + carriedDrift.y);
        const float sumZ =
            Narrow(static_cast<long double>(crossZ) + carriedDrift.z);

        const float scaledX =
            Narrow(static_cast<long double>(sumX) * scale);
        const float scaledY =
            Narrow(static_cast<long double>(sumY) * scale);
        const long double wideZ = static_cast<long double>(sumZ) * scale;
        const float scaledZ = Narrow(wideZ);

        const long double lengthSquared =
            static_cast<long double>(scaledX) * scaledX +
            (static_cast<long double>(scaledY) * scaledY + wideZ * scaledZ);
        const float length =
            ::nfs::Named<RootFn>(&::nfs::math::SquareRootRaw)(Narrow(lengthSquared));
        if (NFS_OBJ(sharedFloatZero) == length) {
            break;
        }

        const long double wideFirst =
            static_cast<long double>(scaledX) * NFS_OBJ(earlySharedFloatNegativeOne);
        const long double wideSecond =
            static_cast<long double>(scaledY) * NFS_OBJ(earlySharedFloatNegativeOne);
        const float shortSecond = Narrow(wideSecond);
        const float shortThird =
            Narrow(static_cast<long double>(scaledZ) *
                   NFS_OBJ(earlySharedFloatNegativeOne));
        const float shortFirst = Narrow(wideFirst);

        if (index == 0) {
            Vec& published = At<Vec>(self, 0xf0u);
            published.x = shortFirst;
            published.y = shortSecond;
            published.z = shortThird;

            Vec& scaledSum = At<Vec>(self, 0xd8u);
            scaledSum.x = Narrow(static_cast<long double>(sumX) *
                                 NFS_OBJ(earlySharedFloatNegativeOne));
            scaledSum.y = Narrow(static_cast<long double>(sumY) *
                                 NFS_OBJ(earlySharedFloatNegativeOne));
            scaledSum.z = Narrow(static_cast<long double>(sumZ) *
                                 NFS_OBJ(earlySharedFloatNegativeOne));
        } else {
            const long double fraction =
                static_cast<long double>(index) / steps;

            Vec direction;
            direction.x = Narrow(wideFirst * fraction);
            direction.y = Narrow(shortSecond * fraction);
            direction.z = Narrow(shortThird * fraction);

            Vec driftStep = {0.0f, 0.0f, 0.0f};
            Vec spinStep = {0.0f, 0.0f, 0.0f};
            ::nfs::CodeAt<StepFn>(0x00486da0u)(self, &direction, &sampled,
                                               state, &driftStep, &spinStep);

            carriedDrift.x =
                Narrow(static_cast<long double>(driftStep.x) +
                       carriedDrift.x);
            carriedDrift.y =
                Narrow(static_cast<long double>(driftStep.y) +
                       carriedDrift.y);
            carriedDrift.z =
                Narrow(static_cast<long double>(driftStep.z) +
                       carriedDrift.z);

            carriedSpin.x =
                Narrow(static_cast<long double>(spinStep.x) + carriedSpin.x);
            carriedSpin.y =
                Narrow(static_cast<long double>(spinStep.y) + carriedSpin.y);
            carriedSpin.z =
                Narrow(static_cast<long double>(spinStep.z) + carriedSpin.z);

            driftTotal.x =
                Narrow(static_cast<long double>(driftTotal.x) + driftStep.x);
            driftTotal.y =
                Narrow(static_cast<long double>(driftTotal.y) + driftStep.y);
            driftTotal.z =
                Narrow(static_cast<long double>(driftTotal.z) + driftStep.z);

            spinTotal.x =
                Narrow(static_cast<long double>(spinTotal.x) + spinStep.x);
            spinTotal.y =
                Narrow(static_cast<long double>(spinTotal.y) + spinStep.y);
            spinTotal.z =
                Narrow(static_cast<long double>(spinTotal.z) + spinStep.z);
        }

        ++index;
        if (index >= steps) {
            break;
        }
    }

    if (index == 0) {
        return false;
    }

    drift->x = Narrow(static_cast<long double>(driftTotal.x) + drift->x);
    drift->y = Narrow(static_cast<long double>(driftTotal.y) + drift->y);
    drift->z = Narrow(static_cast<long double>(driftTotal.z) + drift->z);

    spin->x = Narrow(static_cast<long double>(spinTotal.x) + spin->x);
    spin->y = Narrow(static_cast<long double>(spinTotal.y) + spin->y);
    spin->z = Narrow(static_cast<long double>(spinTotal.z) + spin->z);
    return true;
}

}  // namespace nfs::stepaccum

NFS_BIND_CODE(0x0048a910, nfs::stepaccum::AccumulateSteps_48a910);
NFS_DIAGNOSTIC_CODE(0x0048a910, nfs::stepaccum::AccumulateSteps_48a910);
