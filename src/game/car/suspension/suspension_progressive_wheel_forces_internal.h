#pragma once
#include "game/car/suspension/suspension_progressive_wheel_forces.h"
#include "game/car/suspension/suspension_wheel_forces_internal.h"
#include "game/sim/clock.h"
#include "core/opaque.h"
namespace nfs::car {
namespace wheel_forces {
// Additional damper observations complement the accepted axle prefix.
struct __attribute__((may_alias)) AxleResponseAttributes {
    volatile float exponent[2];
    Scalar progression[2];
    volatile float travel[2], ride[2];
    unsigned char unk_20[8];
    volatile float rebound[2], bump[2], spring[2], valve[2], sway[2];
    unsigned char unk_50[8];
    volatile float blowout;
};
struct __attribute__((may_alias)) LandingAttributes {
    unsigned char unk_00[0x4c];
    volatile float torqueScale;
};
struct __attribute__((may_alias)) HeightSetting {
    unsigned char unk_00[0xc];
    Scalar extraRide;
};
struct __attribute__((may_alias)) ClampedWheel {
    Wheel force;
    unsigned char unk_108[0xc];
    Scalar clampTime;
};
inline void StampClamp(Wheel& wheel, unsigned time) {
    reinterpret_cast<ClampedWheel&>(wheel).clampTime.bits=time;
}
using TractionScaleFn=long double NFS_THISCALL(void*);
using HeightSourceFn=void* NFS_THISCALL(void*);
using SpinFn=void NFS_THISCALL(void*,const void*);
struct TractionScaleTable { unsigned char unk_00[4]; TractionScaleFn* scale; };
struct HeightSourceTable { unsigned char unk_00[0xcc]; HeightSourceFn* height; };
struct SpinBodyTable { unsigned char unk_00[0x64]; SpinFn* spin; };
using SimpleLoadedFn=long double NFS_THISCALL(void*,float,unsigned,unsigned,float,unsigned,unsigned);
using RacerLoadedFn=long double NFS_THISCALL(void*,float,float,unsigned,float,unsigned);
using FreeWheelFn=void NFS_THISCALL(void*,unsigned);
static_assert(offsetof(AxleResponseAttributes, progression)==8);
static_assert(offsetof(AxleResponseAttributes, travel)==0x10);
static_assert(offsetof(AxleResponseAttributes, ride)==0x18);
static_assert(offsetof(AxleResponseAttributes, rebound)==0x28);
static_assert(offsetof(AxleResponseAttributes, bump)==0x30);
static_assert(offsetof(AxleResponseAttributes, spring)==0x38);
static_assert(offsetof(AxleResponseAttributes, valve)==0x40);
static_assert(offsetof(AxleResponseAttributes, sway)==0x48);
static_assert(offsetof(AxleResponseAttributes, blowout)==0x58);
static_assert(offsetof(LandingAttributes, torqueScale)==0x4c);
static_assert(offsetof(HeightSetting, extraRide)==0xc);
static_assert(sizeof(Wheel)==0x108);
static_assert(offsetof(ClampedWheel, clampTime)==0x114);
#if defined(__i386__)
static_assert(offsetof(TractionScaleTable, scale)==4);
static_assert(offsetof(HeightSourceTable, height)==0xcc);
static_assert(offsetof(SpinBodyTable, spin)==0x64);
#endif
template<class Owner> void ForceSpin(Owner& owner,const float* vector){
#if defined(__i386__)
    void* const body=owner.body;TableOf<SpinBodyTable>(body).spin(body,vector);
#else
    owner.runtime->Spin(vector);
#endif
}
inline float ForceLandingScale(){return std::bit_cast<float>(0x3fcccccdu);}
}
struct ProgressiveWheelPassContext {
    ChassisState& state;
    float initialStep=0, mass=0;
    unsigned scale=0x3f000000u;
    float time=0;
    unsigned progression[2]{};
    float bump[2]{}, rebound[2]{}, valve[2]{}, exponent[2]{}, spring[2]{}, travel[2]{}, ride[2]{}, sway[4]{};
    float direction[4][3]{};
    unsigned onGround=0;
    float maxDelta=0.0f;
    bool resolved=false;
};
} // namespace nfs::car
