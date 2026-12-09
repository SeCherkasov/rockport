#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/car/render/drawvehicle.h"
#include "game/car/powertrain/engineracer.h"
#include "game/car/vehicles/pvehicle.h"
#include "game/car/vehicles/simplechopper.h"
#include "game/input/player/input_player.h"
#include "game/car/controls/pinput.h"
#include "game/car/suspension/suspensionracer.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// The small bodies of the vehicle physics: fields, empties and constants of
// PVehicle and the behaviours attached to it.
//
// One hundred and sixteen, out of msvc/ where the shape batches had swept
// them. The class each name carries -- PVehicle nineteen, EngineRacer
// seventeen, SuspensionRacer twelve, DrawVehicle twelve, SuspensionSpline and
// PInput eleven each, SimpleChopper nine -- and the unit EA built them in,
// zPhysicsBehaviors.obj for eighty-eight and zPhysics.obj for twenty-eight.
// Both witnesses were established apart and both say physics; the routing
// verdict says msvc for most, and that verdict is our own scaffolding talking.
//
// The offsets are wide -- 0x17a4, 0x2dc, 0x1620 -- because these objects are
// large and what is known about them is one field at a time. Nothing here
// knows their layout; each body says where it read and nothing more.

namespace nfs::car {
namespace {

// Field access off an object base, by offset. The offsets are read from the
// disassembler; nothing here knows the layout of the objects themselves.
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace

// 0x00669480
void NFS_THISCALL PVehicle_OnDebugDraw(void*) {}
// 0x0066BC00
bool Physics_Info_HasRunflatTires() { return false; }
// 0x00686A00
unsigned NFS_THISCALL PhysicsObject_GetEntity(void* self) { return At<unsigned>(self, 0x54); }
// 0x00686A20
unsigned NFS_THISCALL PhysicsObject_GetPlayer(void* self) { return At<unsigned>(self, 0x58); }
// 0x00686A30
unsigned NFS_THISCALL PhysicsObject_GetSimableType(void* self) { return At<unsigned>(self, 0x30); }
// 0x00686A80
unsigned NFS_THISCALL Get_686a80(void* self) { return At<unsigned>(self, 0x2c); }
// 0x00686A90
unsigned NFS_THISCALL Get_686a90(void* self) { return At<unsigned>(self, 0x2c); }
// 0x00686AA0
unsigned NFS_THISCALL PhysicsObject_GetOwnerHandle(void* self) { return At<unsigned>(self, 0x34); }
// 0x00686AB0
unsigned NFS_THISCALL Get_686ab0(void* self) { return At<unsigned>(self, 0x4c); }
// 0x00686AC0
unsigned NFS_THISCALL Get_686ac0(void* self) { return At<unsigned>(self, 0x4c); }
// 0x00688070
::nfs::attrib::Attrib_Instance* NFS_THISCALL PVehicle_GetVehicleAttributes(void* self) {
    // This interface starts at fullobject + 0xAC.
    auto* const vehicle = reinterpret_cast<PVehicle*>(
        static_cast<unsigned char*>(self) - 0xac);
    return &vehicle->attributes;
}
// 0x00688080
void* NFS_THISCALL PVehicle_GetVehicleClass(void* self) { return static_cast<unsigned char*>(self) + 0x6c; }
// 0x00688090
void* NFS_THISCALL PVehicle_GetVehicleName(void* self) {
    // self is the subobject at +0xAC; the object starts 0xAC below.
    auto* const vehicle = reinterpret_cast<PVehicle*>(
        static_cast<unsigned char*>(self) - 0xac);
    return At<void*>(vehicle->field_d8, 0x24);
}
// 0x006880B0
unsigned NFS_THISCALL PVehicle_GetDriverClass(void* self) {
    // self is the subobject at +0xAC; the object starts 0xAC below.
    auto* const vehicle = reinterpret_cast<PVehicle*>(
        static_cast<unsigned char*>(self) - 0xac);
    return vehicle->driverClass;
}
// 0x006880D0
unsigned char NFS_THISCALL PVehicle_GetForceStop(void* self) {
    // self is the subobject at +0xAC; the object starts 0xAC below.
    auto* const vehicle = reinterpret_cast<PVehicle*>(
        static_cast<unsigned char*>(self) - 0xac);
    return vehicle->forceStopBits;
}
// 0x006880E0
unsigned char NFS_THISCALL PVehicle_IsOffWorld(void* self) {
    // self is the subobject at +0xAC; the object starts 0xAC below.
    auto* const vehicle = reinterpret_cast<PVehicle*>(
        static_cast<unsigned char*>(self) - 0xac);
    return vehicle->field_188;
}
// 0x00688120
float NFS_THISCALL PVehicle_GetOffscreenTime(void* self) {
    // self is the subobject at +0xAC; the object starts 0xAC below.
    auto* const vehicle = reinterpret_cast<PVehicle*>(
        static_cast<unsigned char*>(self) - 0xac);
    return vehicle->offscreenTime;
}
// 0x00688130
float NFS_THISCALL PVehicle_GetOnScreenTime(void* self) {
    // self is the subobject at +0xAC; the object starts 0xAC below.
    auto* const vehicle = reinterpret_cast<PVehicle*>(
        static_cast<unsigned char*>(self) - 0xac);
    return vehicle->onscreenTime;
}
// 0x00688190
float NFS_THISCALL PVehicle_GetAbsoluteSpeed(void* self) {
    // self is the subobject at +0xAC; the object starts 0xAC below.
    auto* const vehicle = reinterpret_cast<PVehicle*>(
        static_cast<unsigned char*>(self) - 0xac);
    return vehicle->absoluteSpeed;
}
// 0x006881A0
float NFS_THISCALL PVehicle_GetSpeedometer(void* self) {
    // self is the subobject at +0xAC; the object starts 0xAC below.
    auto* const vehicle = reinterpret_cast<PVehicle*>(
        static_cast<unsigned char*>(self) - 0xac);
    return vehicle->speedometer;
}
// 0x006881B0
float NFS_THISCALL PVehicle_GetSpeed(void* self) {
    // self is the subobject at +0xAC; the object starts 0xAC below.
    auto* const vehicle = reinterpret_cast<PVehicle*>(
        static_cast<unsigned char*>(self) - 0xac);
    return vehicle->signedSpeed;
}
// 0x006881E0
bool PVehicle_IsCollidingWithSoftBarrier() { return false; }
// 0x006881F0
unsigned char NFS_THISCALL PVehicle_IsAnimating(void* self) {
    // self is the subobject at +0xAC; the object starts 0xAC below.
    auto* const vehicle = reinterpret_cast<PVehicle*>(
        static_cast<unsigned char*>(self) - 0xac);
    return vehicle->animationState;
}
// 0x00688230
unsigned NFS_THISCALL PVehicle_GetAIVehiclePtr(void* self) { return At<unsigned>(self, 0x54); }
// 0x00688240
float NFS_THISCALL PVehicle_GetSlipAngle(void* self) {
    // self is the subobject at +0xAC; the object starts 0xAC below.
    auto* const vehicle = reinterpret_cast<PVehicle*>(
        static_cast<unsigned char*>(self) - 0xac);
    return vehicle->slipAngle;
}
// 0x00688260
unsigned NFS_THISCALL PVehicle_GetCustomizations(void* self) { return At<unsigned>(self, 0x38); }
// 0x006882A0
unsigned NFS_THISCALL PVehicle_GetEventSequencer(void* self) {
    // self is the subobject at +0x2C; the object starts 0x2C below.
    auto* const vehicle = reinterpret_cast<PVehicle*>(
        static_cast<unsigned char*>(self) - 0x2c);
    return vehicle->field_110;
}
// 0x0068D310
float NFS_THISCALL Chassis_GetRenderMotion(void* self) {
    return At<float>(At<void*>(self, 0x2c), 0x60);
}
// 0x0068F590
void NFS_THISCALL SuspensionRacer_OnDebugDraw(void*) {}
// 0x00691D30
void NFS_STDCALL EngineRacer_OnAttributeChange(unsigned, unsigned) {}
// 0x006933B0
void NFS_THISCALL SimpleChopper_Reset(void*) {}
// 0x00693920
unsigned NFS_THISCALL DrawVehicle_GetCausality(void* self) {
    // `self` is the IModel sub-object at +0x54 of the DrawVehicle.
    return reinterpret_cast<DrawVehicle*>(static_cast<unsigned char*>(self) - 0x54)->field_7c;
}
// 0x00694150
void NFS_STDCALL SoundCar_OnServiceTire(unsigned, unsigned, unsigned) {}
// 0x0069CB80
// 0x0069CB90
// 0x0069CBA0
// 0x0069CBB0
// 0x0069CBC0
// 0x0069CC10
// 0x0069CC20
// 0x0069CC30
// 0x0069CC40
// 0x0069CC80
// 0x0069CC90
// 0x006A03A0
float NFS_THISCALL EngineRacer_GetRPM(void* self) { return At<float>(self, 0x12c); }
// 0x006A03B0
float NFS_THISCALL EngineRacer_GetMaxRPM(void* self) {
    return At<float>(At<void*>(self, 0xf8), 0x54);
}
// 0x006A03C0
float NFS_THISCALL EngineRacer_GetPeakTorqueRPM(void* self) { return At<float>(self, 0x13c); }
// 0x006A03D0
float NFS_THISCALL EngineRacer_GetRedline(void* self) {
    return At<float>(At<void*>(self, 0xf8), 0x58);
}
// 0x006A03E0
float NFS_THISCALL EngineRacer_GetMinRPM(void* self) {
    return At<float>(At<void*>(self, 0xf8), 0x5c);
}
// 0x006A03F0
float NFS_THISCALL EngineRacer_GetNOSCapacity(void* self) {
    // self is the subobject at +0x54; the object starts 0x54 below.
    auto* const engine = reinterpret_cast<EngineRacer*>(
        static_cast<unsigned char*>(self) - 0x54);
    return engine->field_f8;
}
// 0x006A0400
float NFS_THISCALL EngineRacer_GetNOSBoost(void* self) {
    // self is the subobject at +0x54; the object starts 0x54 below.
    auto* const engine = reinterpret_cast<EngineRacer*>(
        static_cast<unsigned char*>(self) - 0x54);
    return engine->field_fc;
}
// 0x006A0460
float NFS_THISCALL EngineRacer_GetNOSFlowRate(void* self) {
    // self is the subobject at +0x54; the object starts 0x54 below.
    auto* const engine = reinterpret_cast<EngineRacer*>(
        static_cast<unsigned char*>(self) - 0x54);
    return At<float>(engine->field_124, 0x8);
}
// 0x006A04D0
unsigned char NFS_THISCALL EngineRacer_IsEngineBraking(void* self) {
    auto* const engine = static_cast<EngineRacer*>(self);
    return engine->field_108;
}
// 0x006A0500
unsigned NFS_THISCALL EngineRacer_IsReversing(void* self) {
    return At<void*>(self, 0x38) == nullptr ? 1u : 0u;
}
// 0x006A0520
float NFS_THISCALL EngineRacer_GetInductionPSI(void* self) { return At<float>(self, 0x34); }
// 0x006A0530
float NFS_THISCALL EngineRacer_InductionSpool(void* self) { return At<float>(self, 0x30); }
// 0x006A0540
float NFS_THISCALL EngineRacer_GetMaxInductionPSI(void* self) {
    // self is the subobject at +0x60; the object starts 0x60 below.
    auto* const engine = reinterpret_cast<EngineRacer*>(
        static_cast<unsigned char*>(self) - 0x60);
    return At<float>(engine->field_138, 0x14);
}
// 0x006A0550
unsigned char NFS_THISCALL EngineRacer_IsBlown(void* self) {
    // self is the subobject at +0x78; the object starts 0x78 below.
    auto* const engine = reinterpret_cast<EngineRacer*>(
        static_cast<unsigned char*>(self) - 0x78);
    return engine->field_1a4;
}
// 0x006A0580
float NFS_THISCALL EngineRacer_GetDriveTorque(void* self) { return At<float>(self, 0x34); }
// 0x006A05E0
unsigned char EngineRacer_UseRevLimiter() { return 0x1u; }
// 0x006A1E70
float SimpleChopper_GetPower() { return *reinterpret_cast<float*>(NFS_AT(sharedUnitAndBaseInterface)); }
// 0x006A1E80
float SimpleChopper_GetRPM() { return *reinterpret_cast<float*>(NFS_AT(sharedMillisecondsPerSecond)); }
// 0x006A1E90
float SimpleChopper_GetMaxRPM() { return *reinterpret_cast<float*>(NFS_AT(rdata_008AB8E0)); }
// 0x006A1EA0
float SimpleChopper_GetRedline() { return *reinterpret_cast<float*>(NFS_AT(rdata_008AB8E4)); }
// 0x006A1ED0
void NFS_STDCALL SimpleChopper_MatchSpeed(unsigned) {}
// 0x006A1EF0
bool SimpleChopper_IsNOSEngaged() { return false; }
// 0x006A1F00
bool SimpleChopper_HasNOS() { return false; }
// 0x006A1F50
void NFS_THISCALL SimpleChopper_MaxDeceleration(void* self, unsigned char value) {
    // self is the subobject at +0x4C; the object starts 0x4C below.
    auto* const chopper = reinterpret_cast<SimpleChopper*>(
        static_cast<unsigned char*>(self) - 0x4c);
    chopper->field_c4 = value;
}
// 0x006A3EE0
void NFS_THISCALL SoundCar_Reset(void*) {}
// 0x006A3EF0
void NFS_STDCALL SoundCar_OnTaskSimulate(unsigned) {}
// 0x006A3F20
float NFS_THISCALL SoundCar_GetRPM(void* self) { return At<float>(self, 0x30); }
// 0x006A94B0
float NFS_THISCALL SuspensionRacer_GetWheelTraction(void* self, unsigned index) {
    void* const entry =
        reinterpret_cast<void*>(At<unsigned>(self, 0x168 + index * 4));
    return At<float>(entry, 0x110);
}
// 0x006A94D0
float NFS_THISCALL SuspensionRacer_GetWheelRadius(void* self, unsigned index) {
    void* const entry =
        reinterpret_cast<void*>(At<unsigned>(self, 0x168 + index * 4));
    return At<float>(entry, 0xc4);
}
// 0x006A94F0
float NFS_THISCALL SuspensionRacer_GetWheelSlip(void* self, unsigned index) {
    void* const entry =
        reinterpret_cast<void*>(At<unsigned>(self, 0x168 + index * 4));
    return At<float>(entry, 0xf0);
}
// 0x006A9510
float NFS_THISCALL SuspensionRacer_GetToleratedSlip(void* self, unsigned index) {
    void* const entry =
        reinterpret_cast<void*>(At<unsigned>(self, 0x168 + index * 4));
    return At<float>(entry, 0x124);
}
// 0x006A9530
float NFS_THISCALL SuspensionRacer_GetWheelSkid(void* self, unsigned index) {
    void* const entry =
        reinterpret_cast<void*>(At<unsigned>(self, 0x168 + index * 4));
    return At<float>(entry, 0x130);
}
// 0x006A9550
float NFS_THISCALL SuspensionRacer_GetWheelLoad(void* self, unsigned index) {
    void* const entry =
        reinterpret_cast<void*>(At<unsigned>(self, 0x168 + index * 4));
    return At<float>(entry, 0xd4);
}
// 0x006A95E0
void NFS_STDCALL SuspensionRacer_ApplyVehicleEntryForces(unsigned, unsigned, unsigned) {}
// 0x006A9610
float NFS_THISCALL SuspensionRacer_GetCompression(void* self, unsigned index) {
    void* const entry =
        reinterpret_cast<void*>(At<unsigned>(self, 0x168 + index * 4));
    return At<float>(entry, 0x78);
}
// 0x006A96C0
unsigned NFS_THISCALL SuspensionRacer_GetNumWheelsOnGround(void* self) {
    auto* const obj = static_cast<::nfs::car::SuspensionRacer*>(self);
    return obj->field_b0;
}
// 0x006A9710
float NFS_THISCALL SuspensionRacer_GetWheelSlipAngle(void* self, unsigned index) {
    void* const entry =
        reinterpret_cast<void*>(At<unsigned>(self, 0x168 + index * 4));
    return At<float>(entry, 0x118);
}
// 0x006AE200
float NFS_THISCALL SuspensionSpline_GetWheelAngularVelocity(void* self, unsigned index) {
    void* const entry =
        reinterpret_cast<void*>(At<unsigned>(self, 0x134 + index * 4));
    return At<float>(entry, 0xd0);
}
// 0x006AE220
float NFS_THISCALL SuspensionSpline_GetWheelRadius(void* self, unsigned index) {
    void* const entry =
        reinterpret_cast<void*>(At<unsigned>(self, 0x134 + index * 4));
    return At<float>(entry, 0xcc);
}
// 0x006AE240
float NFS_THISCALL SuspensionSpline_GetWheelSlip(void* self, unsigned index) {
    void* const entry =
        reinterpret_cast<void*>(At<unsigned>(self, 0x134 + index * 4));
    return At<float>(entry, 0xd4);
}
// 0x006AE270
float NFS_THISCALL SuspensionSpline_GetWheelSkid(void* self, unsigned index) {
    void* const entry =
        reinterpret_cast<void*>(At<unsigned>(self, 0x134 + index * 4));
    return At<float>(entry, 0xe0);
}
// 0x006AE290
float NFS_THISCALL SuspensionSpline_GetWheelLoad(void* self, unsigned index) {
    void* const entry =
        reinterpret_cast<void*>(At<unsigned>(self, 0x134 + index * 4));
    return At<float>(entry, 0xe4);
}
// 0x006AE2E0
void NFS_STDCALL SuspensionSpline_SetWheelAngularVelocity(unsigned, unsigned) {}
// 0x006AE340
void NFS_STDCALL SuspensionSpline_ApplyVehicleEntryForces(unsigned, unsigned, unsigned) {}
// 0x006AE370
float NFS_THISCALL SuspensionSpline_GetCompression(void* self, unsigned index) {
    void* const entry =
        reinterpret_cast<void*>(At<unsigned>(self, 0x134 + index * 4));
    return At<float>(entry, 0x78);
}
// 0x006AE420
unsigned NFS_THISCALL SuspensionSpline_GetNumWheelsOnGround(void* self) { return At<unsigned>(self, 0x98); }
// 0x006AE450
float NFS_THISCALL SuspensionSpline_GetMaxSteering(void* self) { return At<float>(self, 0x9c); }
// 0x006AE460
float NFS_THISCALL SuspensionSpline_GetWheelSlipAngle(void* self, unsigned index) {
    void* const entry =
        reinterpret_cast<void*>(At<unsigned>(self, 0x134 + index * 4));
    return At<float>(entry, 0xdc);
}
// 0x006B3CD0
float NFS_THISCALL EngineDragster_GetOverRev(void* self) { return At<float>(self, 0x1c); }
// 0x006B7C60
void NFS_THISCALL RBVehicle_SetCollisionMass(void* self, unsigned value) { At<unsigned>(self, 0x3c) = value; }
// 0x006B7C90
void* NFS_THISCALL RBVehicle_GetPlayerReactions(void* self) { return static_cast<unsigned char*>(self) + 0x50; }
// 0x006B8990
float NFS_THISCALL DamageVehicle_InShock(void* self) { return At<float>(self, 0x1c); }
// 0x006B8F40
void NFS_STDCALL DrawVehicle_OnProcessFrame(unsigned) {}
// 0x006B8FA0
unsigned NFS_THISCALL DrawVehicle_GetCollisionGeometry(void* self) { return At<unsigned>(self, 0x14); }
// 0x006B8FE0
unsigned DrawVehicle_GetParentModel() { return 0; }
// 0x006B8FF0
unsigned char DrawVehicle_IsRootModel() { return 0x1u; }
// 0x006B9010
float NFS_THISCALL DrawVehicle_GetCausalityTime(void* self) { return At<float>(self, 0x2c); }
// 0x006B9050
void NFS_STDCALL DrawVehicle_OnAttached(unsigned) {}
// 0x006B9060
void NFS_STDCALL DrawVehicle_OnDetached(unsigned) {}
// 0x006B90C0
unsigned NFS_THISCALL DrawVehicle_GetModelHandle(void* self) { return At<unsigned>(self, 0x10); }
// 0x006BBBE0
void NFS_THISCALL DrawCar_Reset(void*) {}
// 0x006BBBF0
void NFS_STDCALL DrawCar_OnTaskSimulate(unsigned) {}

}  // namespace nfs::car

NFS_BIND_CODE(0x00669480, nfs::car::PVehicle_OnDebugDraw);
NFS_DIAGNOSTIC_CODE(0x00669480, nfs::car::PVehicle_OnDebugDraw);
NFS_BIND_CODE(0x0066bc00, nfs::car::Physics_Info_HasRunflatTires);
NFS_DIAGNOSTIC_CODE(0x0066bc00, nfs::car::Physics_Info_HasRunflatTires);
NFS_BIND_CODE(0x00686a00, nfs::car::PhysicsObject_GetEntity);
NFS_DIAGNOSTIC_CODE(0x00686a00, nfs::car::PhysicsObject_GetEntity);
NFS_BIND_CODE(0x00686a20, nfs::car::PhysicsObject_GetPlayer);
NFS_DIAGNOSTIC_CODE(0x00686a20, nfs::car::PhysicsObject_GetPlayer);
NFS_BIND_CODE(0x00686a30, nfs::car::PhysicsObject_GetSimableType);
NFS_DIAGNOSTIC_CODE(0x00686a30, nfs::car::PhysicsObject_GetSimableType);
NFS_BIND_CODE(0x00686a80, nfs::car::Get_686a80);
NFS_DIAGNOSTIC_CODE(0x00686a80, nfs::car::Get_686a80);
NFS_BIND_CODE(0x00686a90, nfs::car::Get_686a90);
NFS_DIAGNOSTIC_CODE(0x00686a90, nfs::car::Get_686a90);
NFS_BIND_CODE(0x00686aa0, nfs::car::PhysicsObject_GetOwnerHandle);
NFS_DIAGNOSTIC_CODE(0x00686aa0, nfs::car::PhysicsObject_GetOwnerHandle);
NFS_BIND_CODE(0x00686ab0, nfs::car::Get_686ab0);
NFS_DIAGNOSTIC_CODE(0x00686ab0, nfs::car::Get_686ab0);
NFS_BIND_CODE(0x00686ac0, nfs::car::Get_686ac0);
NFS_DIAGNOSTIC_CODE(0x00686ac0, nfs::car::Get_686ac0);
NFS_BIND_CODE(0x00688070, nfs::car::PVehicle_GetVehicleAttributes);
NFS_DIAGNOSTIC_CODE(0x00688070, nfs::car::PVehicle_GetVehicleAttributes);
NFS_BIND_CODE(0x00688080, nfs::car::PVehicle_GetVehicleClass);
NFS_DIAGNOSTIC_CODE(0x00688080, nfs::car::PVehicle_GetVehicleClass);
NFS_BIND_CODE(0x00688090, nfs::car::PVehicle_GetVehicleName);
NFS_DIAGNOSTIC_CODE(0x00688090, nfs::car::PVehicle_GetVehicleName);
NFS_BIND_CODE(0x006880b0, nfs::car::PVehicle_GetDriverClass);
NFS_DIAGNOSTIC_CODE(0x006880b0, nfs::car::PVehicle_GetDriverClass);
NFS_BIND_CODE(0x006880d0, nfs::car::PVehicle_GetForceStop);
NFS_DIAGNOSTIC_CODE(0x006880d0, nfs::car::PVehicle_GetForceStop);
NFS_BIND_CODE(0x006880e0, nfs::car::PVehicle_IsOffWorld);
NFS_DIAGNOSTIC_CODE(0x006880e0, nfs::car::PVehicle_IsOffWorld);
NFS_BIND_CODE(0x00688120, nfs::car::PVehicle_GetOffscreenTime);
NFS_DIAGNOSTIC_CODE(0x00688120, nfs::car::PVehicle_GetOffscreenTime);
NFS_BIND_CODE(0x00688130, nfs::car::PVehicle_GetOnScreenTime);
NFS_DIAGNOSTIC_CODE(0x00688130, nfs::car::PVehicle_GetOnScreenTime);
NFS_BIND_CODE(0x00688190, nfs::car::PVehicle_GetAbsoluteSpeed);
NFS_DIAGNOSTIC_CODE(0x00688190, nfs::car::PVehicle_GetAbsoluteSpeed);
NFS_BIND_CODE(0x006881a0, nfs::car::PVehicle_GetSpeedometer);
NFS_DIAGNOSTIC_CODE(0x006881a0, nfs::car::PVehicle_GetSpeedometer);
NFS_BIND_CODE(0x006881b0, nfs::car::PVehicle_GetSpeed);
NFS_DIAGNOSTIC_CODE(0x006881b0, nfs::car::PVehicle_GetSpeed);
NFS_BIND_CODE(0x006881e0, nfs::car::PVehicle_IsCollidingWithSoftBarrier);
NFS_DIAGNOSTIC_CODE(0x006881e0, nfs::car::PVehicle_IsCollidingWithSoftBarrier);
NFS_BIND_CODE(0x006881f0, nfs::car::PVehicle_IsAnimating);
NFS_DIAGNOSTIC_CODE(0x006881f0, nfs::car::PVehicle_IsAnimating);
NFS_BIND_CODE(0x00688230, nfs::car::PVehicle_GetAIVehiclePtr);
NFS_DIAGNOSTIC_CODE(0x00688230, nfs::car::PVehicle_GetAIVehiclePtr);
NFS_BIND_CODE(0x00688240, nfs::car::PVehicle_GetSlipAngle);
NFS_DIAGNOSTIC_CODE(0x00688240, nfs::car::PVehicle_GetSlipAngle);
NFS_BIND_CODE(0x00688260, nfs::car::PVehicle_GetCustomizations);
NFS_DIAGNOSTIC_CODE(0x00688260, nfs::car::PVehicle_GetCustomizations);
NFS_BIND_CODE(0x006882a0, nfs::car::PVehicle_GetEventSequencer);
NFS_DIAGNOSTIC_CODE(0x006882a0, nfs::car::PVehicle_GetEventSequencer);
NFS_BIND_CODE(0x0068d310, nfs::car::Chassis_GetRenderMotion);
NFS_DIAGNOSTIC_CODE(0x0068d310, nfs::car::Chassis_GetRenderMotion);
NFS_BIND_CODE(0x0068f590, nfs::car::SuspensionRacer_OnDebugDraw);
NFS_DIAGNOSTIC_CODE(0x0068f590, nfs::car::SuspensionRacer_OnDebugDraw);
NFS_BIND_CODE(0x00691d30, nfs::car::EngineRacer_OnAttributeChange);
NFS_DIAGNOSTIC_CODE(0x00691d30, nfs::car::EngineRacer_OnAttributeChange);
NFS_BIND_CODE(0x006933b0, nfs::car::SimpleChopper_Reset);
NFS_DIAGNOSTIC_CODE(0x006933b0, nfs::car::SimpleChopper_Reset);
NFS_BIND_CODE(0x00693920, nfs::car::DrawVehicle_GetCausality);
NFS_DIAGNOSTIC_CODE(0x00693920, nfs::car::DrawVehicle_GetCausality);
NFS_BIND_CODE(0x00694150, nfs::car::SoundCar_OnServiceTire);
NFS_DIAGNOSTIC_CODE(0x00694150, nfs::car::SoundCar_OnServiceTire);


NFS_BIND_CODE(0x006a03a0, nfs::car::EngineRacer_GetRPM);
NFS_DIAGNOSTIC_CODE(0x006a03a0, nfs::car::EngineRacer_GetRPM);
NFS_BIND_CODE(0x006a03b0, nfs::car::EngineRacer_GetMaxRPM);
NFS_DIAGNOSTIC_CODE(0x006a03b0, nfs::car::EngineRacer_GetMaxRPM);
NFS_BIND_CODE(0x006a03c0, nfs::car::EngineRacer_GetPeakTorqueRPM);
NFS_DIAGNOSTIC_CODE(0x006a03c0, nfs::car::EngineRacer_GetPeakTorqueRPM);
NFS_BIND_CODE(0x006a03d0, nfs::car::EngineRacer_GetRedline);
NFS_DIAGNOSTIC_CODE(0x006a03d0, nfs::car::EngineRacer_GetRedline);
NFS_BIND_CODE(0x006a03e0, nfs::car::EngineRacer_GetMinRPM);
NFS_DIAGNOSTIC_CODE(0x006a03e0, nfs::car::EngineRacer_GetMinRPM);
NFS_BIND_CODE(0x006a03f0, nfs::car::EngineRacer_GetNOSCapacity);
NFS_DIAGNOSTIC_CODE(0x006a03f0, nfs::car::EngineRacer_GetNOSCapacity);
NFS_BIND_CODE(0x006a0400, nfs::car::EngineRacer_GetNOSBoost);
NFS_DIAGNOSTIC_CODE(0x006a0400, nfs::car::EngineRacer_GetNOSBoost);
NFS_BIND_CODE(0x006a0460, nfs::car::EngineRacer_GetNOSFlowRate);
NFS_DIAGNOSTIC_CODE(0x006a0460, nfs::car::EngineRacer_GetNOSFlowRate);
NFS_BIND_CODE(0x006a04d0, nfs::car::EngineRacer_IsEngineBraking);
NFS_DIAGNOSTIC_CODE(0x006a04d0, nfs::car::EngineRacer_IsEngineBraking);
NFS_BIND_CODE(0x006a0500, nfs::car::EngineRacer_IsReversing);
NFS_DIAGNOSTIC_CODE(0x006a0500, nfs::car::EngineRacer_IsReversing);
NFS_BIND_CODE(0x006a0520, nfs::car::EngineRacer_GetInductionPSI);
NFS_DIAGNOSTIC_CODE(0x006a0520, nfs::car::EngineRacer_GetInductionPSI);
NFS_BIND_CODE(0x006a0530, nfs::car::EngineRacer_InductionSpool);
NFS_DIAGNOSTIC_CODE(0x006a0530, nfs::car::EngineRacer_InductionSpool);
NFS_BIND_CODE(0x006a0540, nfs::car::EngineRacer_GetMaxInductionPSI);
NFS_DIAGNOSTIC_CODE(0x006a0540, nfs::car::EngineRacer_GetMaxInductionPSI);
NFS_BIND_CODE(0x006a0550, nfs::car::EngineRacer_IsBlown);
NFS_DIAGNOSTIC_CODE(0x006a0550, nfs::car::EngineRacer_IsBlown);
NFS_BIND_CODE(0x006a0580, nfs::car::EngineRacer_GetDriveTorque);
NFS_DIAGNOSTIC_CODE(0x006a0580, nfs::car::EngineRacer_GetDriveTorque);
NFS_BIND_CODE(0x006a05e0, nfs::car::EngineRacer_UseRevLimiter);
NFS_DIAGNOSTIC_CODE(0x006a05e0, nfs::car::EngineRacer_UseRevLimiter);
NFS_BIND_CODE(0x006a1e70, nfs::car::SimpleChopper_GetPower);
NFS_DIAGNOSTIC_CODE(0x006a1e70, nfs::car::SimpleChopper_GetPower);
NFS_BIND_CODE(0x006a1e80, nfs::car::SimpleChopper_GetRPM);
NFS_DIAGNOSTIC_CODE(0x006a1e80, nfs::car::SimpleChopper_GetRPM);
NFS_BIND_CODE(0x006a1e90, nfs::car::SimpleChopper_GetMaxRPM);
NFS_DIAGNOSTIC_CODE(0x006a1e90, nfs::car::SimpleChopper_GetMaxRPM);
NFS_BIND_CODE(0x006a1ea0, nfs::car::SimpleChopper_GetRedline);
NFS_DIAGNOSTIC_CODE(0x006a1ea0, nfs::car::SimpleChopper_GetRedline);
NFS_BIND_CODE(0x006a1ed0, nfs::car::SimpleChopper_MatchSpeed);
NFS_DIAGNOSTIC_CODE(0x006a1ed0, nfs::car::SimpleChopper_MatchSpeed);
NFS_BIND_CODE(0x006a1ef0, nfs::car::SimpleChopper_IsNOSEngaged);
NFS_DIAGNOSTIC_CODE(0x006a1ef0, nfs::car::SimpleChopper_IsNOSEngaged);
NFS_BIND_CODE(0x006a1f00, nfs::car::SimpleChopper_HasNOS);
NFS_DIAGNOSTIC_CODE(0x006a1f00, nfs::car::SimpleChopper_HasNOS);
NFS_BIND_CODE(0x006a1f50, nfs::car::SimpleChopper_MaxDeceleration);
NFS_DIAGNOSTIC_CODE(0x006a1f50, nfs::car::SimpleChopper_MaxDeceleration);
NFS_BIND_CODE(0x006a3ee0, nfs::car::SoundCar_Reset);
NFS_DIAGNOSTIC_CODE(0x006a3ee0, nfs::car::SoundCar_Reset);
NFS_BIND_CODE(0x006a3ef0, nfs::car::SoundCar_OnTaskSimulate);
NFS_DIAGNOSTIC_CODE(0x006a3ef0, nfs::car::SoundCar_OnTaskSimulate);
NFS_BIND_CODE(0x006a3f20, nfs::car::SoundCar_GetRPM);
NFS_DIAGNOSTIC_CODE(0x006a3f20, nfs::car::SoundCar_GetRPM);
NFS_BIND_CODE(0x006a94b0, nfs::car::SuspensionRacer_GetWheelTraction);
NFS_DIAGNOSTIC_CODE(0x006a94b0, nfs::car::SuspensionRacer_GetWheelTraction);
NFS_BIND_CODE(0x006a94d0, nfs::car::SuspensionRacer_GetWheelRadius);
NFS_DIAGNOSTIC_CODE(0x006a94d0, nfs::car::SuspensionRacer_GetWheelRadius);
NFS_BIND_CODE(0x006a94f0, nfs::car::SuspensionRacer_GetWheelSlip);
NFS_DIAGNOSTIC_CODE(0x006a94f0, nfs::car::SuspensionRacer_GetWheelSlip);
NFS_BIND_CODE(0x006a9510, nfs::car::SuspensionRacer_GetToleratedSlip);
NFS_DIAGNOSTIC_CODE(0x006a9510, nfs::car::SuspensionRacer_GetToleratedSlip);
NFS_BIND_CODE(0x006a9530, nfs::car::SuspensionRacer_GetWheelSkid);
NFS_DIAGNOSTIC_CODE(0x006a9530, nfs::car::SuspensionRacer_GetWheelSkid);
NFS_BIND_CODE(0x006a9550, nfs::car::SuspensionRacer_GetWheelLoad);
NFS_DIAGNOSTIC_CODE(0x006a9550, nfs::car::SuspensionRacer_GetWheelLoad);
NFS_BIND_CODE(0x006a95e0, nfs::car::SuspensionRacer_ApplyVehicleEntryForces);
NFS_DIAGNOSTIC_CODE(0x006a95e0, nfs::car::SuspensionRacer_ApplyVehicleEntryForces);
NFS_BIND_CODE(0x006a9610, nfs::car::SuspensionRacer_GetCompression);
NFS_DIAGNOSTIC_CODE(0x006a9610, nfs::car::SuspensionRacer_GetCompression);
NFS_BIND_CODE(0x006a96c0, nfs::car::SuspensionRacer_GetNumWheelsOnGround);
NFS_DIAGNOSTIC_CODE(0x006a96c0, nfs::car::SuspensionRacer_GetNumWheelsOnGround);
NFS_BIND_CODE(0x006a9710, nfs::car::SuspensionRacer_GetWheelSlipAngle);
NFS_DIAGNOSTIC_CODE(0x006a9710, nfs::car::SuspensionRacer_GetWheelSlipAngle);
NFS_BIND_CODE(0x006ae200, nfs::car::SuspensionSpline_GetWheelAngularVelocity);
NFS_DIAGNOSTIC_CODE(0x006ae200, nfs::car::SuspensionSpline_GetWheelAngularVelocity);
NFS_BIND_CODE(0x006ae220, nfs::car::SuspensionSpline_GetWheelRadius);
NFS_DIAGNOSTIC_CODE(0x006ae220, nfs::car::SuspensionSpline_GetWheelRadius);
NFS_BIND_CODE(0x006ae240, nfs::car::SuspensionSpline_GetWheelSlip);
NFS_DIAGNOSTIC_CODE(0x006ae240, nfs::car::SuspensionSpline_GetWheelSlip);
NFS_BIND_CODE(0x006ae270, nfs::car::SuspensionSpline_GetWheelSkid);
NFS_DIAGNOSTIC_CODE(0x006ae270, nfs::car::SuspensionSpline_GetWheelSkid);
NFS_BIND_CODE(0x006ae290, nfs::car::SuspensionSpline_GetWheelLoad);
NFS_DIAGNOSTIC_CODE(0x006ae290, nfs::car::SuspensionSpline_GetWheelLoad);
NFS_BIND_CODE(0x006ae2e0, nfs::car::SuspensionSpline_SetWheelAngularVelocity);
NFS_DIAGNOSTIC_CODE(0x006ae2e0, nfs::car::SuspensionSpline_SetWheelAngularVelocity);
NFS_BIND_CODE(0x006ae340, nfs::car::SuspensionSpline_ApplyVehicleEntryForces);
NFS_DIAGNOSTIC_CODE(0x006ae340, nfs::car::SuspensionSpline_ApplyVehicleEntryForces);
NFS_BIND_CODE(0x006ae370, nfs::car::SuspensionSpline_GetCompression);
NFS_DIAGNOSTIC_CODE(0x006ae370, nfs::car::SuspensionSpline_GetCompression);
NFS_BIND_CODE(0x006ae420, nfs::car::SuspensionSpline_GetNumWheelsOnGround);
NFS_DIAGNOSTIC_CODE(0x006ae420, nfs::car::SuspensionSpline_GetNumWheelsOnGround);
NFS_BIND_CODE(0x006ae450, nfs::car::SuspensionSpline_GetMaxSteering);
NFS_DIAGNOSTIC_CODE(0x006ae450, nfs::car::SuspensionSpline_GetMaxSteering);
NFS_BIND_CODE(0x006ae460, nfs::car::SuspensionSpline_GetWheelSlipAngle);
NFS_DIAGNOSTIC_CODE(0x006ae460, nfs::car::SuspensionSpline_GetWheelSlipAngle);
NFS_BIND_CODE(0x006b3cd0, nfs::car::EngineDragster_GetOverRev);
NFS_DIAGNOSTIC_CODE(0x006b3cd0, nfs::car::EngineDragster_GetOverRev);
NFS_BIND_CODE(0x006b7c60, nfs::car::RBVehicle_SetCollisionMass);
NFS_DIAGNOSTIC_CODE(0x006b7c60, nfs::car::RBVehicle_SetCollisionMass);
NFS_BIND_CODE(0x006b7c90, nfs::car::RBVehicle_GetPlayerReactions);
NFS_DIAGNOSTIC_CODE(0x006b7c90, nfs::car::RBVehicle_GetPlayerReactions);
NFS_BIND_CODE(0x006b8990, nfs::car::DamageVehicle_InShock);
NFS_DIAGNOSTIC_CODE(0x006b8990, nfs::car::DamageVehicle_InShock);
NFS_BIND_CODE(0x006b8f40, nfs::car::DrawVehicle_OnProcessFrame);
NFS_DIAGNOSTIC_CODE(0x006b8f40, nfs::car::DrawVehicle_OnProcessFrame);
NFS_BIND_CODE(0x006b8fa0, nfs::car::DrawVehicle_GetCollisionGeometry);
NFS_DIAGNOSTIC_CODE(0x006b8fa0, nfs::car::DrawVehicle_GetCollisionGeometry);
NFS_BIND_CODE(0x006b8fe0, nfs::car::DrawVehicle_GetParentModel);
NFS_DIAGNOSTIC_CODE(0x006b8fe0, nfs::car::DrawVehicle_GetParentModel);
NFS_BIND_CODE(0x006b8ff0, nfs::car::DrawVehicle_IsRootModel);
NFS_DIAGNOSTIC_CODE(0x006b8ff0, nfs::car::DrawVehicle_IsRootModel);
NFS_BIND_CODE(0x006b9010, nfs::car::DrawVehicle_GetCausalityTime);
NFS_DIAGNOSTIC_CODE(0x006b9010, nfs::car::DrawVehicle_GetCausalityTime);
NFS_BIND_CODE(0x006b9050, nfs::car::DrawVehicle_OnAttached);
NFS_DIAGNOSTIC_CODE(0x006b9050, nfs::car::DrawVehicle_OnAttached);
NFS_BIND_CODE(0x006b9060, nfs::car::DrawVehicle_OnDetached);
NFS_DIAGNOSTIC_CODE(0x006b9060, nfs::car::DrawVehicle_OnDetached);
NFS_BIND_CODE(0x006b90c0, nfs::car::DrawVehicle_GetModelHandle);
NFS_DIAGNOSTIC_CODE(0x006b90c0, nfs::car::DrawVehicle_GetModelHandle);
NFS_BIND_CODE(0x006bbbe0, nfs::car::DrawCar_Reset);
NFS_DIAGNOSTIC_CODE(0x006bbbe0, nfs::car::DrawCar_Reset);
NFS_BIND_CODE(0x006bbbf0, nfs::car::DrawCar_OnTaskSimulate);
NFS_DIAGNOSTIC_CODE(0x006bbbf0, nfs::car::DrawCar_OnTaskSimulate);
