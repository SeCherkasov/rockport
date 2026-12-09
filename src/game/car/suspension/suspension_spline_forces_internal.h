#pragma once

#include <bit>
#include "core/hook.h"
#include "game/sim/clock.h"
#include "game/car/suspension/suspensionspline.h"
#include "game/car/suspension/chassis_state.h"
#include "game/car/suspension/suspension_wheel.h"
#include "game/math/calculation.h"
#include "game/car/suspension/progressive_wheel_body.h"
#include "game/car/suspension/spline_wheel_state.h"
#include "game/car/suspension/suspension_wheel_forces_internal.h"
#if defined(__i386__)
#include "core/x87.h"
#include "game/math/legacy/rawmath.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#endif

namespace nfs::math {
void TransformVector_401670(const void*, const void*, void*);
void TransformPoint(const float*, const void*, float*);
}
namespace nfs::car {

namespace spline_forces {
using Scalar = ChassisStateScalar;
using Vector = ChassisStateVector;
// These views describe only storage observed by the force pass. They do not
// establish ownership or replace the surrounding suspension/wheel lifetimes.
struct __attribute__((may_alias)) Attributes {
    volatile float exponentInput[2]{};
    Scalar progression[2];
    volatile float travel[2]{};
    volatile float ride[2]{};
    unsigned char unk_20[8];
    volatile float rebound[2]{};
    volatile float bump[2]{};
    volatile float spring[2]{};
    volatile float valve[2]{};
    volatile float sway[2]{};
    unsigned char unk_50[8];
    volatile float blowout;
};
struct __attribute__((may_alias)) Friction {
    unsigned char unk_00[0x20];
    volatile float coefficient[2]{};
    unsigned char unk_28[0x10];
    volatile float cap[2]{};
};
using Wheel = SuspensionWheel;
#if defined(__i386__)
struct __attribute__((may_alias)) Storage {
    unsigned char unk_00[0x4c];
    volatile unsigned wheelListTable;
    unsigned char unk_50[0x50];
    Friction* volatile friction;
    unsigned char unk_a4[0x10];
    Attributes* volatile attributes;
    unsigned char unk_b8[0x1c];
    void* volatile body;
    unsigned char unk_d8[0xc];
    volatile unsigned loadedWheels;
    unsigned char unk_e8[0x98];
    Wheel* volatile wheels[4];
};
#else
using Storage=SplineWheelForceState;
#endif
struct __attribute__((may_alias)) Basis {
    Vector right;
    unsigned char unk_0c[4];
    Vector up;
    unsigned char unk_1c[4];
    Vector forward;
};
using ConvertFn = void NFS_THISCALL(void*, float*, int);
using ResolveFn = void NFS_THISCALL(void*, const float*, const float*);
using LiftFn = void NFS_THISCALL(void*, unsigned);
using CountFn = unsigned NFS_THISCALL(void*);
struct BodyTable {
    unsigned char unk_00[0x7c];
    LiftFn* lift;
    unsigned char unk_80[4];
    ResolveFn* resolve;
    unsigned char unk_88[0x18];
    ConvertFn* localToWorld;
    ConvertFn* worldToLocal;
};
struct ListTable { unsigned char unk_00[8]; CountFn* count; };
static_assert(offsetof(Attributes, progression) == 8);
static_assert(offsetof(Attributes, travel) == 0x10);
static_assert(offsetof(Attributes, ride) == 0x18);
static_assert(offsetof(Attributes, bump) == 0x30);
static_assert(offsetof(Attributes, spring) == 0x38);
static_assert(offsetof(Attributes, valve) == 0x40);
static_assert(offsetof(Attributes, rebound) == 0x28);
static_assert(offsetof(Attributes, sway) == 0x48);
static_assert(offsetof(Attributes, blowout) == 0x58);
static_assert(offsetof(Friction, coefficient) == 0x20);
static_assert(offsetof(Friction, cap) == 0x38);
static_assert(offsetof(Wheel, groundNormal) == 0x3c);
static_assert(offsetof(Wheel, worldPosition) == 0x4c);
static_assert(offsetof(Wheel, force) == 0x5c);
static_assert(offsetof(Wheel, airTime) == 0x68);
static_assert(offsetof(Wheel, anchor) == 0x6c);
static_assert(offsetof(Wheel, compression) == 0x78);
static_assert(offsetof(Wheel, velocity) == 0x8c);
static_assert(offsetof(Wheel, locked) == 0xc4);
static_assert(offsetof(Wheel, radius) == 0xcc);
static_assert(offsetof(Wheel, previousRolling) == 0xd8);
static_assert(offsetof(Wheel, previousLateral) == 0xe0);
#if defined(__i386__)
static_assert(offsetof(Storage, wheelListTable) == 0x4c);
static_assert(offsetof(Storage, friction) == 0xa0);
static_assert(offsetof(Storage, attributes) == 0xb4);
static_assert(offsetof(Storage, body) == 0xd4);
static_assert(offsetof(Storage, loadedWheels) == 0xe4);
static_assert(offsetof(Storage, wheels) == 0x180);
static_assert(sizeof(Storage) == sizeof(SuspensionSpline));
#endif
static_assert(offsetof(Basis, up) == 0x10);
static_assert(offsetof(Basis, forward) == 0x20);
#if defined(__i386__)
static_assert(offsetof(BodyTable, resolve) == 0x84);
static_assert(offsetof(BodyTable, localToWorld) == 0xa0);
static_assert(offsetof(BodyTable, worldToLocal) == 0xa4);
#endif
inline Storage& View(SuspensionSpline& owner) {
#if defined(__i386__)
    return reinterpret_cast<Storage&>(owner);
#else
    return *owner.forces;
#endif
}
inline Basis& Axes(ChassisState& state) {
    return reinterpret_cast<Basis&>(state);
}
template<class Table> Table& TableOf(void* object) {
    return **reinterpret_cast<Table* volatile*>(object);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
inline float Narrow(math::Calculation value) {
    volatile float result = static_cast<float>(value);
    return result;
}
inline long double Wide(float value) { return value; }
inline float Zero() {return 0;}
inline float One() {return 1;}
// Native6AE8DB..6AE8F3 stores the front product, then changes its wide
// sign before the other F32 store. A stored-F32 negation changes directed
// rounding. This seam keeps both results from the same wide value.
inline void StoreFrontSway(long double value, float& first, float& second) {
    wheel_forces::StoreFrontSway(value,first,second);
}
// Proven physical boundaries of the existing wheel providers. Their bodies
// and their remaining consumers are outside this operation.
inline void Place(Storage& storage,unsigned index,Wheel& wheel,ChassisState& state,const float* cog,unsigned step,float height) {
#if defined(__i386__)
    (void)storage;(void)index;
    ::nfs::Named<decltype(SuspensionWheel::PlaceContactEntry)>(&SuspensionWheel::PlaceContactEntry)(&wheel,&state.residualMotion,&state.worldAxisX,&state,cog,step,wheel.radius.bits,1,state.bodyWord,height);
#else
    WheelPlacementArguments p{};p.spin=&state.residualMotion;p.linearVelocity=&state.worldAxisX;p.matrixOrSink.pointer=&state;p.centreOrSpeedSquared.pointer=cog;p.scaleOrHalfTravel.bits=step;p.extra.bits=wheel.radius.bits;p.snap.bits=1;p.bodyWorld=state.bodyWorld;p.travel.value=height;
    wheel.PlaceContact(p,storage.runtime->Contact(index));
#endif
}
} // namespace spline_forces

union SuspensionForceVector { float values[3]; unsigned bits[3]; };

struct SuspensionForceContext {
    ChassisState& state;
    float initialStep=0;
    float mass=0;
    unsigned onGround = 0;
    float maxDelta = 0.0f;
    float rotatedCog[3]{};
    float worldCog[3]{};
    unsigned progression[2]{};
    float bump[2]{}, rebound[2]{}, valve[2]{}, exponent[2]{};
    float spring[2]{}, travel[2]{}, ride[2]{}, sway[4]{};
    unsigned direction[4][3]{};
    float forceSum[3]{}, torqueSum[3]{};
    bool resolved = false;
};
} // namespace nfs::car
