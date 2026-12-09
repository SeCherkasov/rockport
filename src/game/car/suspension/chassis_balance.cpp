#include "game/car/suspension/chassis_balance_view.h"
#include "core/original.h"
#include "game/car/suspension/chassis_balance.h"
#include <cstddef>
#include <bit>
#include <cstdint>

namespace nfs::car {
namespace {
using AliasWord = unsigned __attribute__((may_alias));
unsigned RawWord(const volatile void* address) {
    return *static_cast<const volatile AliasWord*>(address);
}
float FloatWord(unsigned bits) { return std::bit_cast<float>(bits); }
using math::Calculation;
constexpr float inchesToMetres = 0x1.a02752p-6f;
// Only the fields used by these balance operations are described here.
struct __attribute__((may_alias)) BalanceAttributes {
    unsigned char unk_00[0x18];
    float rearReachInches;
    float frontReachInches;
    unsigned char unk_20[0x30];
    float bodyHeightInches;
    float lowerPosition;
    unsigned char unk_58[0x0c];
    float upperPosition;
    unsigned char unk_68[4];
    float shiftBias;
};
static_assert(offsetof(BalanceAttributes, rearReachInches) == 0x18);
static_assert(offsetof(BalanceAttributes, frontReachInches) == 0x1c);
static_assert(offsetof(BalanceAttributes, bodyHeightInches) == 0x50);
static_assert(offsetof(BalanceAttributes, lowerPosition) == 0x54);
static_assert(offsetof(BalanceAttributes, upperPosition) == 0x64);
static_assert(offsetof(BalanceAttributes, shiftBias) == 0x6c);
const volatile BalanceAttributes& Attributes(const ChassisBalanceView& chassis) {
    void* const pointer = chassis.attributes;
    return *static_cast<const volatile BalanceAttributes*>(pointer);
}
using AxleFn = Calculation NFS_THISCALL(void*, int);
using ObjectFn = void* NFS_THISCALL(void*);
using ReadFn = Calculation NFS_THISCALL(void*);
#if defined(__i386__)
using PositionFn = void* NFS_THISCALL(void*, float*);
#else
using PositionFn = const unsigned*(void*, void*);
#endif
using PlaceFn = void NFS_THISCALL(void*, const float*);
#if defined(__i386__)
struct WheelBalanceTable {
    void* unk_00[14];
    AxleFn* volatile steering;
    void* unk_3c[4];
    ObjectFn* volatile balanceGate;
    void* unk_50[2];
    AxleFn* volatile slip;
};
static_assert(offsetof(WheelBalanceTable, steering) == 14 * sizeof(void*));
static_assert(offsetof(WheelBalanceTable, balanceGate) == 19 * sizeof(void*));
static_assert(offsetof(WheelBalanceTable, slip) == 22 * sizeof(void*));
constexpr unsigned bodySlot = 0x54, speedSlot = 0x2c, vectorSlot = 0x48;
constexpr unsigned balanceSlot = 0x90, placeSlot = 0x38;
#else
using WheelBalanceTable = ChassisNativeWheelTable;
constexpr unsigned bodySlot = offsetof(ChassisNativeOwnerTable, body);
constexpr unsigned speedSlot = offsetof(ChassisNativeBodyTable, speed);
constexpr unsigned vectorSlot = offsetof(ChassisNativeBodyTable, vector);
constexpr unsigned balanceSlot = offsetof(ChassisNativeVehicleTable, balanceEnabled);
constexpr unsigned placeSlot = offsetof(ChassisNativeActuatorTable, place);
#endif
WheelBalanceTable& WheelTable(void* wheelList) {
    return **reinterpret_cast<WheelBalanceTable* volatile*>(wheelList);
}

// Accepted provider slots: fresh table and slot on each call.
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    const auto table = *reinterpret_cast<std::uintptr_t volatile*>(object);
    return *reinterpret_cast<Fn* volatile*>(table + offset);
}
template<class Real> float ReadAxleAverage(void* list, bool steering) {
    const volatile float second = steering ? WheelTable(list).steering(list, 1)
                                  : WheelTable(list).slip(list, 1);
    const Real first = steering ? WheelTable(list).steering(list, 0)
                                      : WheelTable(list).slip(list, 0);
    return (first + second) * Real(0.5f);
}
float ReadBodySpeed(const ChassisBalanceView& chassis) {
    void* const owner = chassis.owner;
    void* const body = Slot<ObjectFn>(owner, bodySlot)(owner);
    return Slot<ReadFn>(body, speedSlot)(body);
}
struct Geometry {
    unsigned upperBits;
    float span;
    unsigned carriedYBits;
};
template<class Real> Geometry GatherGeometry(const ChassisBalanceView& chassis, CenterOfGravityArguments& arguments) {
    const auto& attributes = Attributes(chassis);
    const unsigned upper = RawWord(&attributes.upperPosition);
    const volatile float span = Real(FloatWord(upper)) - attributes.lowerPosition;
    void* const owner = chassis.owner;
    void* const body = Slot<ObjectFn>(owner, bodySlot)(owner);
    float position[3];
    const void* const reply = Slot<PositionFn>(body, vectorSlot)(body, position);
    const Real shift = arguments.shift;
    const unsigned carriedY = RawWord(static_cast<const unsigned char*>(reply) + 4);
    const Real biased = shift + Attributes(chassis).shiftBias;
    arguments.shift = biased * Real(0x1.47ae14p-7f);
    return {upper, span, carriedY};
}
template<class Real> void CalculatePlacement(const ChassisBalanceView& chassis, CenterOfGravityArguments& arguments,
                        const Geometry& geometry, float (&point)[3]) {
    void* const list = chassis.wheels;

#if defined(__i386__)
    const bool gate = WheelTable(list).balanceGate(list) != nullptr;
#else
    const bool gate = WheelTable(list).selected(list) != 0;
#endif
    const Real factor = gate ? Real(arguments.shift) : Real(0.5f);
    const Real positionZ =
        (Real(FloatWord(geometry.upperBits)) - geometry.span) * factor + geometry.span;
    const auto& attributes = Attributes(chassis);
    const Real bodyHeight = Real(attributes.bodyHeightInches) * Real(inchesToMetres);
    const Real height = Real(arguments.heightInches) * Real(inchesToMetres);
    arguments.shift = Real(attributes.frontReachInches) * Real(inchesToMetres) + height;
    const Real rear = Real(attributes.rearReachInches) * Real(inchesToMetres) + height;
    const Real reach = rear > arguments.shift ? rear : Real(arguments.shift);
    const Real carried = FloatWord(geometry.carriedYBits);
    point[0] = 0.0f;
    point[1] = bodyHeight - (reach + carried);
    point[2] = positionZ;
}
}  // namespace

Calculation CalculateUndersteerFactor(const ChassisBalanceView& chassis) {
    return math::WithPrecision([&]<class Real>() -> Calculation {
        void* const list = chassis.wheels;
        const volatile float steering = ReadAxleAverage<Real>(list, true);
        const volatile float slip = ReadAxleAverage<Real>(list, false);
        const volatile float speed = ReadBodySpeed(chassis);
        void* const neighbor = chassis.neighbor;
        if (Slot<ReadFn>(neighbor, balanceSlot)(neighbor) > 0.0f &&
            speed > 1.0f && Real(slip) * steering < 0.0f) {
            const Real magnitude = steering < 0.0f ? -Real(steering) : Real(steering);
            const Real result = magnitude / speed;
            return result < 1.0f ? result : Real(1.0f);
        }
        return 0.0;
    });
}

// 68D540 uses the same accepted interfaces, with the two rear skid samples.
Calculation CalculateOversteerFactor(const ChassisBalanceView& chassis) {
    return math::WithPrecision([&]<class Real>() -> Calculation {
        const volatile float speed=ReadBodySpeed(chassis);
        void* const neighbor=chassis.neighbor;
        if(!(Slot<ReadFn>(neighbor,balanceSlot)(neighbor)>0.0f)||!(speed>1.0f))return 0.0;
        void* const list=chassis.wheels;
        const volatile float last=WheelTable(list).steering(list,3);
        const Real first=WheelTable(list).steering(list,2);
        Real average=(first+last)*Real(.5f);
        if(average<0.0f)average=-average;
        const Real result=average/speed;
        return result<1.0f?result:Real(1.0f);
    });
}

void PlaceCenterOfGravity(const ChassisBalanceView& chassis, CenterOfGravityArguments& arguments) {
    math::WithPrecision([&]<class Real>() {
        const Geometry geometry = GatherGeometry<Real>(chassis, arguments);
        float point[3];
        CalculatePlacement<Real>(chassis, arguments, geometry, point);
        void* const sink = chassis.sink;
        Slot<PlaceFn>(sink, placeSlot)(sink, point);
    });
}
namespace {
ChassisBalanceView BalanceView(Chassis& chassis) {

#if defined(__i386__)
    void* const wheels = &chassis.field_4c;
#else
    void* const wheels = chassis.nativeWheelList;
#endif
    return {wheels, chassis.field_34, chassis.field_48, chassis.field_54, chassis.field_78};
}
}
Calculation Chassis::CalculateUndersteerFactor() {
    return car::CalculateUndersteerFactor(BalanceView(*this));
}
Calculation Chassis::CalculateOversteerFactor() {
    return car::CalculateOversteerFactor(BalanceView(*this));
}
void Chassis::PlaceCenterOfGravity(CenterOfGravityArguments& arguments) {
    car::PlaceCenterOfGravity(BalanceView(*this), arguments);
}
}  // namespace nfs::car
