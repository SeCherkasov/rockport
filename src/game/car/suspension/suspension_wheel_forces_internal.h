#pragma once
#include "game/car/suspension/suspension_wheel_forces.h"
#include "game/car/suspension/suspension_wheel.h"
#include "game/math/legacy/rawmath.h"
#include "core/hook.h"
#include "game/math/calculation.h"
#if defined(__i386__)
#include "core/x87.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#endif
#include <bit>
namespace nfs::car {
namespace wheel_forces {
using Scalar=ChassisStateScalar;
using Vector=ChassisStateVector;
struct __attribute__((may_alias)) Row { volatile float value[4]; };
struct __attribute__((may_alias)) Pose { Row right, up, forward, position; };
inline Pose& Axes(ChassisState& state) { return reinterpret_cast<Pose&>(state); }
using CountFn=unsigned NFS_THISCALL(void*);
using ResolveFn=void NFS_THISCALL(void*,const float*,const float*);
using LiftFn=void NFS_THISCALL(void*,unsigned);
struct ListTable { unsigned char unk_00[8]; CountFn* count; };
struct BodyTable { unsigned char unk_00[0x7c]; LiftFn* lift; unsigned char unk_80[4]; ResolveFn* resolve; };
template<class Table> Table& TableOf(void* object) { return **reinterpret_cast<Table* volatile*>(object); }
template<class T> volatile T& Global(unsigned address) { return *reinterpret_cast<volatile T*>(address); }
inline float Narrow(math::Calculation value) { volatile float result=static_cast<float>(value); return result; }
inline math::Calculation Wide(float value) { return value; }
// Native6AD6EC/6AB4C3 stores the front positive F32, then negates the same
// wide value before its opposite F32 store. Rear sway negates rounded F32.
inline void StoreFrontSway(math::Calculation value,float& first,float& second) {
#if defined(__i386__)
    asm volatile("fsts %0\n\tfchs\n\tfstps %1" : "=m"(first), "=m"(second) : "t"(value) : "st");
#else
    first=Narrow(value); second=Narrow(-value);
#endif
}
inline void* Address(const volatile void* value) { return const_cast<void*>(value); }
#if defined(__i386__)
using PlaceFn=decltype(SuspensionWheel::PlaceContactEntry);
#endif
// Existing exact immediate ABI boundaries; no provider implementations moved.
using DirectLoadedFn=void NFS_THISCALL(void*,float,float,float,unsigned);
using SteeredLoadedFn=void NFS_THISCALL(void*,float,float,float,unsigned);
inline float ForceEpsilon(){return std::bit_cast<float>(0x358637bdu);}
inline float ForcePounds(){
#if defined(__i386__)
    return NFS_OBJ(sharedFloat175p1268);
#else
    return 175.1268f;
#endif
}
inline float ForceInches(){
#if defined(__i386__)
    return NFS_OBJ(rdata_008A9388);
#else
    return 0.0254f;
#endif
}
inline float ForceGravity(){
#if defined(__i386__)
    return NFS_OBJ(sharedStandardGravity);
#else
    return 9.81f;
#endif
}
inline float ForceFour(){
#if defined(__i386__)
    return NFS_OBJ(earlySharedFloatFour,.four);
#else
    return 4.0f;
#endif
}
inline float ForceThree(){
#if defined(__i386__)
    return NFS_OBJ(rdata_008AAC70);
#else
    return 3.0f;
#endif
}
inline float ForceMinimumScale(){
#if defined(__i386__)
    return NFS_OBJ(sharedFloat0p3);
#else
    return 0.3f;
#endif
}
inline float ForceQuarter(){
#if defined(__i386__)
    return NFS_OBJ(sharedFloatQuarter);
#else
    return 0.25f;
#endif
}
inline float ForceHalf(){
#if defined(__i386__)
    return NFS_OBJ(sharedGeneralHalf);
#else
    return 0.5f;
#endif
}
template<class Owner> DirectWheelRuntime* ForceRuntime(Owner& owner){
#if defined(__i386__)
    (void)owner;return nullptr;
#else
    return owner.runtime;
#endif
}
template<class Owner> unsigned ForceWheelCount(Owner& owner){
#if defined(__i386__)
    void* const list=Address(&owner.wheelListTable);
    return TableOf<ListTable>(list).count(list);
#else
    return owner.runtime->WheelCount();
#endif
}
template<class Owner> void ForceResolve(Owner& owner,const float* force,const float* torque){
#if defined(__i386__)
    void* const body=owner.body;TableOf<BodyTable>(body).resolve(body,force,torque);
#else
    owner.runtime->Resolve(force,torque);
#endif
}
template<class Owner> void ForceLift(Owner& owner,float delta){
#if defined(__i386__)
    void* const body=owner.body;TableOf<BodyTable>(body).lift(body,std::bit_cast<unsigned>(delta));
#else
    owner.runtime->Lift(delta);
#endif
}
inline void ForcePlace(DirectWheelRuntime* runtime,unsigned index,Wheel* wheel,ChassisState& state,const float* cog,float height){
#if defined(__i386__)
    (void)runtime;(void)index;
    ::nfs::Named<PlaceFn>(&SuspensionWheel::PlaceContactEntry)(wheel,Address(&state.residualMotion),Address(&state.worldAxisX),&state,cog,state.step.bits,wheel->placementInput.bits,1,state.bodyWord,height);
#else
    WheelPlacementArguments placement{};
    placement.spin=Address(&state.residualMotion);placement.linearVelocity=Address(&state.worldAxisX);
    placement.matrixOrSink.pointer=&state;placement.centreOrSpeedSquared.pointer=cog;
    placement.scaleOrHalfTravel.bits=state.step.bits;placement.extra.bits=wheel->placementInput.bits;
    placement.snap.bits=1;placement.bodyWorld=state.bodyWorld;placement.travel.value=height;
    reinterpret_cast<SuspensionWheel*>(wheel)->PlaceContact(placement,runtime->Contact(index));
#endif
}
template<class Owner> float ForceMinimumUpness(Owner& owner){
#if defined(__i386__)
    (void)owner;return NFS_OBJ(data_008F8760,.field_00);
#else
    return owner.runtime->MinimumUpness();
#endif
}

static_assert(offsetof(Pose, up)==0x10);
static_assert(offsetof(Pose, forward)==0x20);
static_assert(offsetof(Pose, position)==0x30);
#if defined(__i386__)
static_assert(offsetof(BodyTable, resolve)==0x84);
#endif
static_assert(offsetof(ListTable, count)==8);
} // namespace wheel_forces
struct WheelForcePassContext {
    ChassisState& state;
    float initialStep=0, mass=0;
    float cog[3]{}, shock[2]{}, spring[2]{}, travel[2]{}, ride[2]{}, sway[4]{};
    unsigned progression[2]{};
    float direction[4][3]{};
    unsigned onGround=0;
    float maxDelta=0.0f;
    unsigned resolved=0;
};
} // namespace nfs::car
