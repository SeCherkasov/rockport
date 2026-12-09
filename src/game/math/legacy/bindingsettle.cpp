#include "game/car/physics/collision_frame_builder.h"
#include "game/car/physics/two_angle_joint.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void TransformVector_401670(const void* vector, const void* matrix, void* out);
}  // namespace nfs::math
namespace nfs::sweep38 {
void NFS_THISCALL AimTowardsPoint_48af30(void* self, const float* target, bool turn);
}  // namespace nfs::sweep38



// 0x0048C5D0, 789 bytes, thiscall -- `this` in ecx, nothing on the stack, bare
// `ret`. One caller: 0x0048C910 (nfs::sweep21::VisitAllBindings), which walks
// the intrusive list whose sentinel is the pair of words at 0x0091132C and
// calls this on every node of it.
//
// Placement. The subsystem is not proven, so the file goes to unknown/ and
// that is debt, not an answer. What was asked: the only caller lives in
// src/game/car/legacy/dispatchreaction.cpp, and of the six things this body calls,
// four are already ours and all four are in unknown/ as well -- 0x00401670 in
// leaves13.cpp, 0x00487160 in sweep21.cpp, 0x0048A910 in stepaccumulate.cpp and
// 0x0048AF30 in sweep38.cpp. No shared global with a small reader set, no
// vtable slot of ours next to it, and the two remaining callees (0x0048A000 and
// 0x0048C270) are not restored anywhere. Nothing points at a named subsystem,
// so none is claimed.
//
// What the body is. `this` binds two objects -- +0x1C and +0x34 -- by a point
// each: +0x10..+0x18 is the first one's anchor in its own frame and
// +0x28..+0x30 the second one's. Both are carried into world space by the
// object's own matrix (virtual slot 0x18) and origin (virtual slot 0x00), the
// two world points are blended by the mass ratio the two objects report
// (virtual slot 0x2C), the blend is handed to the two trackers at +0x0C and
// +0x24, and then the impulse that pulls the pair towards it is solved and
// written back into the objects' two vector slots (0x14 takes what 0x10
// hands out, 0x0C takes what 0x08 does). Last, every child on the list at
// +0x44 is told the blended point.
//
// The two bytes at +0x20 and +0x38 say that an end is pinned, and they steer
// everything: with both set the body does nothing at all, with one set the
// blend degenerates to the other end's point and only the free object is
// solved, and with neither set both are solved together against each other.
// They are re-read at every place the original reads them -- five reads of
// +0x38 and four of +0x20 -- because virtual calls stand in between.
//
// Three things are load-bearing.
//
// The head is a guard, not scaffolding: a null at +0x1C or at +0x34 returns
// before anything is touched, and so does the pair of pinned bytes.
//
// The coprocessor. Every `fstp` of the original into four bytes is a
// narrowing, and at -O3 neither a `float` local nor a cast performs one when
// the expression is made of floats; `Narrow` is the volatile slot that does.
// The one value the original does *not* store is the third product of the
// first point, `r * z`, which stays in st(0) from 0x0048C760 to the `fadd` at
// 0x0048C776 -- so that one is written wide here. The mass ratio is the same
// story from the other side: the first two masses are stored narrow (`fstp
// [esp+0x4C]` and `[esp+0x48]`) and the third read of the first mass is not
// stored at all, so the divisor is a wide value plus a narrow one.
//
// The copies. The original moves every three-word vector with `mov`, never
// through the coprocessor -- the origin it snapshots before asking for the
// matrix, the anchor it reads out of `this`, and the blended point it copies
// into the slot the solver reads. A float assignment on i386 is free to go
// through x87 and would quiet a signalling not-a-number the original leaves
// alone, so those copies are words here.

namespace nfs::math {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

void* Field(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// A real vtable: the table is read out of the object and the object goes in
// ecx, so every one of these is thiscall.
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return reinterpret_cast<Fn*>((*static_cast<void***>(object))[offset / 4u]);
}

inline long double Wide(float value) { return value; }

// One `fstp` of the original into four bytes.
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

// Three words moved as words, the way the original moves them.
void CopyPoint(float* out, const float* in) {
    __builtin_memcpy(&out[0], &in[0], sizeof out[0]);
    __builtin_memcpy(&out[1], &in[1], sizeof out[1]);
    __builtin_memcpy(&out[2], &in[2], sizeof out[2]);
}

// The virtual slots of a bound object.
using PointFn = const float* NFS_THISCALL(void*);          // 0x00 and 0x10
using MatrixFn = const void* NFS_THISCALL(void*);          // 0x18
using TakePointFn = void NFS_THISCALL(void*, const float*);  // 0x0C and 0x14
// 0x2C answers with the value still on the register stack, and the third read
// of it goes straight into an `fadd`. Eighty bits, not thirty-two.
using MassFn = long double NFS_THISCALL(void*);

// 0x00401670 (UMath::Rotate): turn a vector by the three-by-three part of a
// matrix. cdecl, three words, bare `ret`. Replaced by
// nfs::math::TransformVector_401670, hence CodeAt.
using RotateFn = void(const void* vector, const void* matrix, void* out);

// 0x0048AF30: aim one tracker at a point. thiscall, two stack words,
// `ret 0x8`. Replaced by nfs::sweep38::AimTowardsPoint_48af30, hence CodeAt.
using AimFn = void NFS_THISCALL(void* self, const float* target, bool turn);

// CollisionFrameBuilder collects the source interface into the shared frame.

// 0x0048A910: solve one frame against a point. thiscall, two stack words,
// `ret 0x8`, answer in al. Replaced by nfs::stepaccum::AccumulateSteps_48a910,
// hence CodeAt.
using SolveOneFn = bool NFS_THISCALL(void* self, const float* point, int steps);

// 0x0048A000: solve two frames against each other and a point. thiscall,
// three stack words, `ret 0xC`, answer in al. Not ours.
using SolvePairFn = bool NFS_THISCALL(void* self, void* other,
                                      const float* point, int steps);

// 0x0048C270: hand the blended point to one child of the list at +0x44.
// thiscall, one word, `ret 0x4`. Not ours.

// The solver frame 0x00487160 builds. Its size is not a round number chosen
// here: the original stands two of them at [esp+0x50] and [esp+0x164], and
// 0x114 is the distance between them.
struct Frame {
    unsigned words[0x114u / 4u];
};

// The point one solved frame leaves at +0x98 and +0xA4, which go back into
// the object's virtual slots 0x14 and 0x0C.
void PublishFrame(void* object, Frame& frame) {
    Slot<TakePointFn>(object, 0x14)(object, &At<float>(&frame, 0x98));
    Slot<TakePointFn>(object, 0x0c)(object, &At<float>(&frame, 0xa4));
}

// One anchor carried into world space: the object's origin snapshotted first,
// then the anchor turned by the object's matrix, then the two added a word at
// a time.
// The original writes this out twice; GCC left it standing as a call, and a
// call the original does not make is the one thing `make calls` is for.
__attribute__((always_inline)) inline void CarryAnchor(void* object,
                                                       const float* anchor,
                                                       float* world) {
    float origin[3];
    CopyPoint(origin, Slot<PointFn>(object, 0x00)(object));
    CopyPoint(world, anchor);

    float turned[3];
    const void* const matrix = Slot<MatrixFn>(object, 0x18)(object);
    ::nfs::Named<RotateFn>(&::nfs::math::TransformVector_401670)(world, matrix, turned);

    world[0] = Narrow(Wide(turned[0]) + origin[0]);
    world[1] = Narrow(Wide(turned[1]) + origin[1]);
    world[2] = Narrow(Wide(turned[2]) + origin[2]);
}

}  // namespace

void NFS_THISCALL SettleBindingPair_48c5d0(void* self) {
    void* const second = At<void*>(self, 0x34);
    void* const first = At<void*>(self, 0x1c);
    if (first == nullptr || second == nullptr) {
        return;
    }
    if (At<unsigned char>(self, 0x20) != 0 &&
        At<unsigned char>(self, 0x38) != 0) {
        return;
    }

    float firstWorld[3];
    CarryAnchor(first, &At<float>(self, 0x10), firstWorld);

    float secondWorld[3];
    CarryAnchor(second, &At<float>(self, 0x28), secondWorld);

    // How much of the blend the first end owns. A pinned end takes all of it.
    long double share;
    if (At<unsigned char>(self, 0x38) != 0) {
        share = Global<const float>(NFS_AT(sharedFloatZero));  // 0.0f
    } else if (At<unsigned char>(self, 0x20) != 0) {
        share = Global<const float>(NFS_AT(sharedUnitAndBaseInterface));  // 1.0f
    } else {
        const float firstMass = Narrow(Slot<MassFn>(first, 0x2c)(first));
        const float secondMass = Narrow(Slot<MassFn>(second, 0x2c)(second));
        share = Wide(firstMass) /
                (Slot<MassFn>(first, 0x2c)(first) + Wide(secondMass));
    }
    const long double rest = Wide(Global<const float>(NFS_AT(sharedUnitAndBaseInterface))) - share;

    // The blend itself. Five of the six products are stored narrow by the
    // original and the sixth -- the first end's z -- is not stored at all.
    const float restOfSecond[3] = {
        Narrow(Wide(secondWorld[0]) * rest),
        Narrow(Wide(secondWorld[1]) * rest),
        Narrow(Wide(secondWorld[2]) * rest),
    };
    const float shareOfFirst[2] = {
        Narrow(Wide(firstWorld[0]) * share),
        Narrow(Wide(firstWorld[1]) * share),
    };
    const long double shareOfFirstZ = Wide(firstWorld[2]) * share;

    float mixed[3];
    mixed[2] = Narrow(shareOfFirstZ + restOfSecond[2]);
    mixed[0] = Narrow(Wide(shareOfFirst[0]) + restOfSecond[0]);
    mixed[1] = Narrow(Wide(shareOfFirst[1]) + restOfSecond[1]);

    ::nfs::Named<AimFn>(&::nfs::sweep38::AimTowardsPoint_48af30)(Field(self, 0x0c), mixed,
                                      At<unsigned char>(self, 0x20) == 0);
    ::nfs::Named<AimFn>(&::nfs::sweep38::AimTowardsPoint_48af30)(Field(self, 0x24), mixed,
                                      At<unsigned char>(self, 0x38) == 0);

    float carried[3];
    CopyPoint(carried, mixed);

    Frame frame;
    if (At<unsigned char>(self, 0x38) != 0) {
        ::nfs::car::CollisionFrameBuilder(
        *reinterpret_cast<::nfs::car::CollisionFrame*>(&frame)).FromSource(first);
        if (::nfs::CodeAt<SolveOneFn>(0x0048a910u)(&frame, carried, 0x20)) {
            PublishFrame(first, frame);
        }
    } else if (At<unsigned char>(self, 0x20) != 0) {
        ::nfs::car::CollisionFrameBuilder(
        *reinterpret_cast<::nfs::car::CollisionFrame*>(&frame)).FromSource(second);
        if (::nfs::CodeAt<SolveOneFn>(0x0048a910u)(&frame, carried, 0x20)) {
            PublishFrame(second, frame);
        }
    } else {
        Frame other;
        ::nfs::car::CollisionFrameBuilder(
        *reinterpret_cast<::nfs::car::CollisionFrame*>(&frame)).FromSource(first);
        ::nfs::car::CollisionFrameBuilder(
        *reinterpret_cast<::nfs::car::CollisionFrame*>(&other)).FromSource(second);
        if (::nfs::CodeAt<SolvePairFn>(0x0048a000u)(&frame, &other, carried,
                                                     0x20)) {
            PublishFrame(first, frame);
            PublishFrame(second, other);
        }
    }

    // The children. The list at +0x44 is circular and its sentinel is the
    // field itself, so an empty one is the field pointing at its own head.
    for (void* node = At<void*>(At<void*>(self, 0x44), 0);
         node != At<void*>(self, 0x44); node = At<void*>(node, 0)) {
        ::nfs::car::TwoAngleJoint::EnforceLimits(
            static_cast<::nfs::car::TwoAngleJoint*>(At<void*>(node, 0x08)), mixed);
    }
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0048c5d0, nfs::math::SettleBindingPair_48c5d0);
NFS_DIAGNOSTIC_CODE(0x0048c5d0, nfs::math::SettleBindingPair_48c5d0);
