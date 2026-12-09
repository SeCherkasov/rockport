#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/car/physics/two_angle_joint.h"
#include "game/car/physics/collision_frame_builder.h"
#include "game/car/physics/pair_contact_solver.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void RotateByQuaternion(const void* turn, const void* vector, void* result);
void RotateByQuaternionAndOffset(const void* turn, const void* vector, const void* place, void* result);
}  // namespace nfs::math



// 0x0048B290, 778 bytes. thiscall, `ret 0x18` -- the pair in ecx and six stack
// words. One caller, 0x0048C270.
//
// The object holds two body records, at +0x44 and +0x48. Each record carries
// the body it stands for at +0x10 and a gate byte at +0x14 that says the body
// does not move. Which of the three ways the pair is pushed apart depends on
// those two bytes, and all three end the same way: every body that moved is
// handed its new velocity back through its own table.
//
//   * the first body is pinned -- push the second one alone, by the whole
//     amount, and let it go only if the push runs against the contact
//     (`< 0` at 0x0048B31B);
//   * the second body is pinned -- push the first one alone, by minus the
//     amount, and let it go only if the push runs with the contact
//     (`> 0` at 0x0048B3C1). The two tests are not each other's negation and
//     are written apart: mask 0x5 with `jp` is `!(x < 0)`, mask 0x41 with
//     `jne` is `!(x > 0)`, and an unordered product leaves through the same
//     door in both;
//   * neither is pinned -- ask each body what it weighs (slot 0x2C), split the
//     amount between them by the first one's share, push both, and then solve
//     the pair properly: two 0x114-byte frames are built from the two bodies
//     (0x00487160) and handed to 0x00488F70 together with a 0x20-byte block
//     holding the turned axis and the turned, moved place. Only when that
//     answers true does each body get the pair of vectors the frame now
//     carries at +0x98 and +0xA4.
//
// The answer is `true` on every path -- `mov al,1` at both 0x0048B3F2 and
// 0x0048B58E -- including the two where nothing was pushed at all.
//
// Where this belongs the call graph does not say. Its own callees are the two
// geometry helpers in src/game/math (0x005CAEA0, 0x005CB0B0), which every
// subsystem of the game uses, and 0x00487160 in
// src/game/camera/legacy/forwardpairtobinding.cpp; the caller and 0x0048B190 and
// 0x00488F70 are not written yet. A plausible directory is worse than none, so
// it stays here.
//
// The third weight is asked for twice (0x0048B3FE and 0x0048B415) and the
// second reading is the one that stays on the x87 stack at full width: only
// the first two go through a float slot, so they are the ones written as
// `volatile float` here.

namespace nfs::math {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
inline Fn* Slot(void* object, unsigned offset) {
    void* const table = *static_cast<void**>(object);
    return *reinterpret_cast<Fn**>(static_cast<unsigned char*>(table) + offset);
}

float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double Wide(float value) {
    return value;
}

// The frame 0x00487160 fills: the last field it writes is the byte at +0x110,
// and the original leaves 0x114 bytes for each of the two (0x0048B4EB gives
// the first one E-0x228 and 0x0048B502 the second E-0x114).
constexpr unsigned kFrameBytes = 0x114u;

using ValuesFn = const void* NFS_THISCALL(void*);
using WeightFn = long double NFS_THISCALL(void*);
using TakeVectorFn = void NFS_THISCALL(void*, const void*);

using RotateFn = void(const void* turn, const void* vector, void* result);
using RotateAndMoveFn = void(const void* turn, const void* vector,
                             const void* place, void* result);

}  // namespace

bool NFS_THISCALL ApplyPairCorrection_48b290(void* self, const void* axis,
                                             const void* offset,
                                             const void* place, float amount,
                                             const void* turn,
                                             const void* otherTurn) {
    void* const firstRecord = At<void*>(self, 0x44);
    const bool firstPinned = At<unsigned char>(firstRecord, 0x14) != 0;
    void* const secondRecord = At<void*>(self, 0x48);
    void* const second = At<void*>(secondRecord, 0x10);
    void* const first = At<void*>(firstRecord, 0x10);

    // The three words the body turns twice over, copied word for word as the
    // original copies them rather than through the x87 stack.
    unsigned char carried[0x0c];

    if (firstPinned) {
        ::nfs::car::TwoAngleJoint::DriveAnchor(
            static_cast<::nfs::car::TwoAngleJoint*>(self),
            static_cast<::nfs::car::ArticulationAnchor*>(secondRecord),
            static_cast<const float*>(turn), static_cast<const float*>(otherTurn),
            static_cast<const float*>(place), amount);

        const void* const values = Slot<ValuesFn>(second, 0x8)(second);
        ::nfs::StoreWord(carried, 0x0, At<unsigned>(const_cast<void*>(values), 0x0));
        ::nfs::StoreWord(carried, 0x4, At<unsigned>(const_cast<void*>(values), 0x4));
        ::nfs::StoreWord(carried, 0x8, At<unsigned>(const_cast<void*>(values), 0x8));
        ::nfs::Named<RotateFn>(&::nfs::math::RotateByQuaternion)(otherTurn, carried, carried);

        const long double product = Wide(At<float>(carried, 0x4)) * amount;
        if (!(product < Constant(NFS_AT(sharedFloatZero)))) {
            return true;
        }

        ::nfs::StoreWord(carried, 0x4, 0u);
        ::nfs::Named<RotateFn>(&::nfs::math::RotateByQuaternion)(turn, carried, carried);
        Slot<TakeVectorFn>(second, 0xc)(second, carried);
        return true;
    }

    if (At<unsigned char>(secondRecord, 0x14) != 0) {
        ::nfs::car::TwoAngleJoint::DriveAnchor(
            static_cast<::nfs::car::TwoAngleJoint*>(self),
            static_cast<::nfs::car::ArticulationAnchor*>(firstRecord),
            static_cast<const float*>(turn), static_cast<const float*>(otherTurn),
            static_cast<const float*>(place),
            static_cast<float>(Wide(amount) * Constant(NFS_AT(earlySharedFloatNegativeOne))));

        const void* const values = Slot<ValuesFn>(first, 0x8)(first);
        ::nfs::StoreWord(carried, 0x0, At<unsigned>(const_cast<void*>(values), 0x0));
        ::nfs::StoreWord(carried, 0x4, At<unsigned>(const_cast<void*>(values), 0x4));
        ::nfs::StoreWord(carried, 0x8, At<unsigned>(const_cast<void*>(values), 0x8));
        ::nfs::Named<RotateFn>(&::nfs::math::RotateByQuaternion)(otherTurn, carried, carried);

        const long double product = Wide(At<float>(carried, 0x4)) * amount;
        if (!(product > Constant(NFS_AT(sharedFloatZero)))) {
            return true;
        }

        ::nfs::StoreWord(carried, 0x4, 0u);
        ::nfs::Named<RotateFn>(&::nfs::math::RotateByQuaternion)(turn, carried, carried);
        Slot<TakeVectorFn>(first, 0xc)(first, carried);
        return true;
    }

    // Neither body is pinned. The share is the first body's weight over the
    // sum of both; the third call is the same call as the first and its answer
    // is the one that stays wide.
    volatile float firstSlot = Slot<WeightFn>(first, 0x2c)(first);
    const float firstWeight = firstSlot;
    volatile float secondSlot = Slot<WeightFn>(second, 0x2c)(second);
    const float secondWeight = secondSlot;
    const long double again = Slot<WeightFn>(first, 0x2c)(first);

    volatile float shareSlot = Wide(firstWeight) / (again + secondWeight);
    const float share = shareSlot;

    ::nfs::car::TwoAngleJoint::DriveAnchor(
        static_cast<::nfs::car::TwoAngleJoint*>(self),
        static_cast<::nfs::car::ArticulationAnchor*>(firstRecord),
        static_cast<const float*>(turn), static_cast<const float*>(otherTurn),
        static_cast<const float*>(place),
        static_cast<float>(-((Wide(Constant(NFS_AT(sharedUnitAndBaseInterface))) - share) * amount)));
    ::nfs::car::TwoAngleJoint::DriveAnchor(
        static_cast<::nfs::car::TwoAngleJoint*>(self),
        static_cast<::nfs::car::ArticulationAnchor*>(secondRecord),
        static_cast<const float*>(turn), static_cast<const float*>(otherTurn),
        static_cast<const float*>(place),
        static_cast<float>(Wide(share) * amount));

    // The 0x20-byte block 0x00488F70 is handed: the place, turned and moved,
    // over the top of the axis, turned.
    unsigned char block[0x20];
    ::nfs::StoreWord(block, 0x00, 0u);
    ::nfs::StoreWord(block, 0x04, 0u);
    ::nfs::StoreWord(block, 0x08, 0u);
    ::nfs::StoreWord(block, 0x18, 0u);
    ::nfs::StoreWord(block, 0x1c, 0u);
    ::nfs::StoreWord(block, 0x0c, At<unsigned>(const_cast<void*>(axis), 0x0));
    ::nfs::StoreWord(block, 0x10, At<unsigned>(const_cast<void*>(axis), 0x4));
    ::nfs::StoreWord(block, 0x14, At<unsigned>(const_cast<void*>(axis), 0x8));
    ::nfs::Named<RotateFn>(&::nfs::math::RotateByQuaternion)(turn, block + 0x0c, block + 0x0c);
    ::nfs::Named<RotateAndMoveFn>(&::nfs::math::RotateByQuaternionAndOffset)(turn, offset, place, block);

    unsigned char firstFrame[kFrameBytes];
    ::nfs::car::CollisionFrameBuilder(
        *reinterpret_cast<::nfs::car::CollisionFrame*>(firstFrame)).FromSource(first);
    At<unsigned char>(firstFrame, 0xc8) =
        At<unsigned char>(At<void*>(self, 0x44), 0x14);
    At<unsigned>(firstFrame, 0xcc) = 0u;

    unsigned char secondFrame[kFrameBytes];
    ::nfs::car::CollisionFrameBuilder(
        *reinterpret_cast<::nfs::car::CollisionFrame*>(secondFrame)).FromSource(second);
    At<unsigned char>(secondFrame, 0xc8) =
        At<unsigned char>(At<void*>(self, 0x48), 0x14);
    At<unsigned>(secondFrame, 0xcc) = 0u;

    if (!::nfs::car::PairContactSolver(
            *reinterpret_cast<::nfs::car::CollisionFrame*>(secondFrame))
             .Resolve(*reinterpret_cast<::nfs::car::CollisionFrame*>(firstFrame),
                      *reinterpret_cast<::nfs::car::WorldContact*>(block), 0x20)) {
        return true;
    }

    Slot<TakeVectorFn>(first, 0x14)(first, firstFrame + 0x98);
    Slot<TakeVectorFn>(first, 0xc)(first, firstFrame + 0xa4);
    Slot<TakeVectorFn>(second, 0x14)(second, secondFrame + 0x98);
    Slot<TakeVectorFn>(second, 0xc)(second, secondFrame + 0xa4);
    return true;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0048b290, nfs::math::ApplyPairCorrection_48b290);
NFS_DIAGNOSTIC_CODE(0x0048b290, nfs::math::ApplyPairCorrection_48b290);
