#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/attrib/database/attribute_entries.h"
#include "core/field.h"
#include "core/fill.h"
#include "game/car/powertrain/drivetrain_speedometer.h"
#include "core/hook.h"
#include <bit>
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/car/powertrain/engineracer.h"
#include "game/car/powertrain/enginetraffic.h"
#include "game/car/legacy/class_008abd88.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
long double TableAngleScrubbed(float first, float second);;
using TableAngleScrubbedFn = long double(float first, float second);;
}  // namespace nfs::math

namespace nfs::math {
void TurnRowsAboutThirdAxis(const void* source, float turns, void* result);;
using TurnRowsAboutThirdAxisFn = void(const void* source, float turns, void* result);;
void TurnRowsAboutFirstAxis(const void* source, float turns, void* result);;
using TurnRowsAboutFirstAxisFn = void(const void* source, float turns, void* result);;
void InvertRigidTransformInPlace(void* matrix);;
using InvertRigidTransformInPlaceFn = void(void* matrix);;
void MultiplyMatricesBuffered(const void* left, const void* right, void* result);;
using MultiplyMatricesBufferedFn = void(const void* left, const void* right, void* result);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void CrossProduct_444dc0(const float* a, const float* b, float* out);
void MakeTurnAboutSecondAxis(float* matrix, float turns);
}  // namespace nfs::math



// Drive, Magnitude, Place, Speedometer, zPhysicsBehaviors.obj.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace


}  // namespace nfs::car

namespace nfs::car {
namespace {
// The word `back` bytes below `base`: the body is entered on a subobject.
void* Below(void* base, unsigned back) {
    return *reinterpret_cast<void**>(static_cast<unsigned char*>(base) -
                                     back);
}

}  // namespace

// 0x00692580, 188 bytes. Speedometer reading capped by the top speed:
// zero from [0x00890968] when the gear array at [+0x114] is empty (count
// 0x00452940, thiscall); else the top speed ([record+0x34] of the record
// at +0x100, or the default area 0x006269B0 when its array at +0x2C is
// empty) times [0x00890958] is rounded (fstp at 0x006925D8) and
// Physics::Info::Speedometer 0x0066C610 (cdecl, six words, st(0)) gets
// +0x10C, +0xF8, +0x120, [record+0x58], count - 1 and slot +0xCC of the
// owner at -0x4. The reading is answered unless the cap is above zero and
// the reading not below it. Thiscall, no stack words, bare `ret`.
using Speedo692580DefaultFn = void*(unsigned size);
using Speedo692580SlotFn = unsigned NFS_THISCALL(void* self);

long double NFS_THISCALL Speedometer_692580(void* self) {
    const unsigned count =
        ::nfs::attrib::ArrayGetCount(
            reinterpret_cast<const ::nfs::attrib::Array*>(At<void*>(self, 0x114)));
    if (count == 0) {
        return NFS_OBJ(sharedFloatZero);
    }
    unsigned char* const record = At<unsigned char*>(self, 0x100);
    const float* top;
    if (::nfs::attrib::ArrayGetCount(
        reinterpret_cast<const ::nfs::attrib::Array*>(record + 0x2c)) != 0) {
        top = reinterpret_cast<const float*>(record + 0x34);
    } else {
        top = static_cast<const float*>(
            ::nfs::Named<Speedo692580DefaultFn>(&::nfs::attrib::DefaultValuePtr)(4));
    }
    volatile float capSlot =
        static_cast<long double>(*top) * NFS_OBJ(sharedMetresPerSecondPerMilePerHour);
    const unsigned word = At<unsigned>(At<void*>(self, 0x100), 0x58);
    void* const owner = Below(self, 0x4);
    const unsigned extra = Slot<Speedo692580SlotFn>(owner, 0xcc)(owner);
    unsigned char* const at = static_cast<unsigned char*>(self);
    const long double reading = DrivetrainSpeedometer::Read(
        reinterpret_cast<attrib::CollectionHandle*>(at + 0x10c),
        reinterpret_cast<attrib::CollectionHandle*>(at + 0xf8),
        reinterpret_cast<attrib::CollectionHandle*>(at + 0x120),
        word, count - 1, extra);
    const float cap = capSlot;
    // 0x00692608: mask 0x41 + jne answers the reading unless greater.
    if (!(cap > NFS_OBJ(sharedFloatZero))) {
        return reading;
    }
    // 0x00692619: mask 0x5 + jnp keeps the reading only when less.
    if (reading < cap) {
        return reading;
    }
    return cap;
}

}  // namespace nfs::car

namespace nfs::car {
// 0x006932D0, 44 bytes. Calls 0x0066C610 (cdecl, six words, st(0) answer)
// with the fields at +0xEC, +0xD8, +0x100, both arguments and 0, and hands
// its answer back. thiscall, `ret 0x8`.
long double NFS_THISCALL Speedometer_6932d0(void* self, unsigned first,
                                            unsigned second) {
    return DrivetrainSpeedometer::Read(
        &At<attrib::CollectionHandle>(self, 0xec),
        &At<attrib::CollectionHandle>(self, 0xd8),
        &At<attrib::CollectionHandle>(self, 0x100), first, second, 0);
}

}  // namespace nfs::car

namespace nfs::car {
// 0x00693300, 55 bytes. Speedometer of a behaviour (vtable 0x008AB6A0
// slot 94): 0x0066C610 (cdecl, six words, st(0) answer) with +0xA0, +0x8C,
// +0xB4, +0x7C times 0x008A9394 rounded to float (`fstp` at 0x00693316),
// the gear +0x1C and 0. thiscall with no stack words, bare `ret`.
long double NFS_THISCALL Speedometer_693300(void* self) {
    volatile float rpm = At<float>(self, 0x7c) * NFS_OBJ(rdata_008A9394);
    return DrivetrainSpeedometer::Read(
        &At<attrib::CollectionHandle>(self, 0xa0),
        &At<attrib::CollectionHandle>(self, 0x8c),
        &At<attrib::CollectionHandle>(self, 0xb4),
        std::bit_cast<unsigned>(static_cast<float>(rpm)), At<unsigned>(self, 0x1c), 0);
}

}  // namespace nfs::car


namespace nfs::car {
// 0x00693550, 30 bytes. The object at -0x4 answers a record through its
// slot +0xB4 (thiscall, no words) and the float at +0x8 of the record is
// the answer, negated when it is below the float at 0x00890968: `fcom`,
// `test ah,0x5` + `jp` past the `fchs` at 0x00693569, so "not less" and
// "unordered" keep the value. thiscall with no stack words, `ret`.
using Magnitude693550RecordFn = void* NFS_THISCALL(void* self);

float NFS_THISCALL Magnitude_693550(void* self) {
    void* const owner =
        At<void*>(static_cast<unsigned char*>(self) - 0x4, 0x0);
    void* const record = Slot<Magnitude693550RecordFn>(owner, 0xb4)(owner);
    const float value = At<float>(record, 0x8);
    if (value < NFS_OBJ(sharedFloatZero)) {
        return -value;
    }
    return value;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00692580, nfs::car::Speedometer_692580);
NFS_DIAGNOSTIC_CODE(0x00692580, nfs::car::Speedometer_692580);
NFS_BIND_CODE(0x006932d0, nfs::car::Speedometer_6932d0);
NFS_DIAGNOSTIC_CODE(0x006932d0, nfs::car::Speedometer_6932d0);
NFS_BIND_CODE(0x00693300, nfs::car::Speedometer_693300);
NFS_DIAGNOSTIC_CODE(0x00693300, nfs::car::Speedometer_693300);
NFS_BIND_CODE(0x00693550, nfs::car::Magnitude_693550);
NFS_DIAGNOSTIC_CODE(0x00693550, nfs::car::Magnitude_693550);
