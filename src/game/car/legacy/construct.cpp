#include "game/car/suspension/ackerman.h"
#include "game/car/render/draw_car_construction.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/legacy/nodetraits.h"
#include "game/stl/trees/tree.h"
#include "game/car/suspension/chassis.h"
#include "game/math/legacy/ramp.h"
#include "game/math/legacy/table.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
void NFS_THISCALL Emit_6903c0(void* self, void* wheel);
}  // namespace nfs::car
namespace nfs::sim {
}  // namespace nfs::sim

namespace nfs::stl {

void* NFS_THISCALL SortedInsert8(void* self, unsigned key, const void* value);

}  // namespace nfs::stl

namespace nfs::math {
void TransformVector_401670(const void* vector, const void* matrix,
                            void* out);
}  // namespace nfs::math

namespace nfs::attrib {

// Instantiations that live in other translation units. Declaring the template
// without a body makes GCC emit a call to the same weak symbol the other unit
// defines, which is how a replacement written there is reached by name rather
// than through its address. The traits types stay incomplete on purpose: only
// their names take part in the mangling.

struct Lookup_696530;
template <class T>
CollectionHandle* NFS_THISCALL HandleBindByKeyOrDefault(CollectionHandle* self,
                                                        unsigned collection_key);

}  // namespace nfs::attrib

namespace nfs::sweep47 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(self) + offset);
}

// The degree ramp of the steering table, out of .rdata at 0x00890DAC and
// 0x008A0DBC, and the turn it is measured in, at 0x0089095C.
constexpr float kDegreesPerLevel = 15.0f;
constexpr float kDegreeOffset = 45.0f;
constexpr float kTurnsPerDegree = 0.0027777778f;

// A whole turn and half of one, out of .rdata at 0x008AABD8 and 0x008AABD4.
// They are the float pi the game ships, not the one a compiler would fold, so
// they are written to the bit rather than as an expression.
constexpr float kTurn = 6.2831855f;
constexpr float kHalfTurn = 3.1415927f;

// The original reaches the two transcendentals with the x87 instructions and
// not through a library call, so the replacement does too: the argument stays
// in the register at its full width and the result never sees a double.
inline long double Sin(long double value) {
    long double result;
    __asm__("fsin" : "=t"(result) : "0"(value));
    return result;
}

inline long double Cos(long double value) {
    long double result;
    __asm__("fcos" : "=t"(result) : "0"(value));
    return result;
}

}  // namespace

// Defined further down, and called from 0x0069FB20 above it.
void NFS_THISCALL Chassis_ComputeAckerman(void* self, float turns, const void* basis,
                               float* first, float* second);
// 0x0068D640: one state-pointer stack word, RET 4. Keep the original
// pointer for the final halfword guard after the incoming word becomes
// the rounded Ramp key. The Table product remains wide through that guard.
long double NFS_STDCALL Chassis_ComputeTractionScale(void* state) {
    void* const originalState = state;
    long double scale;
    if (At<unsigned short>(originalState, 0xc8) == 1) {
        asm volatile("flds %[constant]"
                     : "=t"(scale)
                     : [constant] "m"(*reinterpret_cast<const float*>(NFS_AT_INT(rdata_008AAC8C)))
                     : "memory");
    } else {
        volatile unsigned inputWord = At<unsigned>(originalState, 0xbc);
        const unsigned input = inputWord;
        asm volatile("fstps %[key]"
                     : [key] "+m"(state)
                     : "t"(::nfs::Named<::nfs::math::RampFn>(
                               &::nfs::math::InverseLerp_401ae0)(
                               __builtin_bit_cast(float, input), 0.0f,
                               __builtin_bit_cast(float, 0x4217fd7eu)))
                     : "st", "memory");
        volatile unsigned roundedWord = reinterpret_cast<unsigned>(state);
        const unsigned key = roundedWord;
        asm volatile("fmuls %[factor]"
                     : "=t"(scale)
                     : "0"(::nfs::Named<::nfs::math::TableGetValueFn>(
                               &::nfs::math::TableGetValue_6533b0)(
                               reinterpret_cast<const void*>(NFS_AT_INT(data_008F8DF4)), __builtin_bit_cast(float, key))),
                       [factor] "m"(*reinterpret_cast<const float*>(NFS_AT_INT(rdata_008AAC8C)))
                     : "memory");
    }
    long double answer;
    asm volatile("cmpw $0, %[guard]\n\t"
                 "jne 1f\n\t"
                 "fstp %%st(0)\n\t"
                 "flds %[override]\n\t"
                 "1:"
                 : "=t"(answer)
                 : "0"(scale), [guard] "m"(At<unsigned short>(originalState, 0xcc)),
                   [override] "m"(*reinterpret_cast<const float*>(NFS_AT_INT(rdata_008AAC9C)))
                 : "cc", "memory");
    return answer;
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using TransformVector_401670Fn = decltype(
    ::nfs::math::TransformVector_401670);
namespace {

// The width the original keeps on the coprocessor stack. A `long double` name
// over an expression built out of floats does not widen it: by type the
// operation is still narrow, and GCC is free to round it when it spills. One
// wide operand per operation is what makes the arithmetic wide, and this is
// how that operand is spelled.
inline long double Wide(float value) { return value; }

}  // namespace



// 0x0068D6A0 -- the steering split. The reference decompilation of this same
// binary calls it Chassis::ComputeAckerman, and the shape agrees: a single
// steering figure in, two wheel directions out, related by the geometry of the
// axle.
//
// The figure arrives in turns and is taken to radians by 2*pi. Anything past
// pi is brought back by one whole turn, and the sign is stripped and
// remembered: the whole of the geometry is done on the magnitude.
//
//     inner = angle
//     outer = (b * angle) / (angle * a + b)
//
// with `a` at +0x20 and `b` at +0x54 of the object at +0x78. The two answers
// then swap places according to the sign: a right turn gives (outer, inner)
// and a left turn gives (angle, -outer). That swap is the Ackerman geometry --
// the wheel on the inside of the corner turns further than the one outside --
// and it is why the same block feeds two different slots.
//
// Each answer leaves as four floats: the unit vector (sin a, 0, cos a) rotated
// by the basis the caller passes, and the angle itself in the fourth word. The
// original rotates in place, handing the same address as source and
// destination; that is safe against our own rotate, and the reason is written
// out in data/alias-baseline.txt.
//
// The zero test is `fcom 0.0f; test ah,0x5; jp`, so an unordered figure keeps
// its sign and takes the right-turn branch.
void NFS_THISCALL Chassis_ComputeAckerman(void* self, float turns, const void* basis, float* first, float* second) {
    auto* const chassis=static_cast<::nfs::car::Chassis*>(self);
    ::nfs::car::ComputeAckerman(*static_cast<const ::nfs::car::AckermanAxle*>(chassis->field_78),turns,basis,first,second);
}

}  // namespace nfs::sweep47

NFS_BIND_CODE(0x0068d640, nfs::sweep47::Chassis_ComputeTractionScale);
NFS_DIAGNOSTIC_CODE(0x0068d640, nfs::sweep47::Chassis_ComputeTractionScale);
NFS_BIND_CODE(0x0068d6a0, nfs::sweep47::Chassis_ComputeAckerman);
NFS_DIAGNOSTIC_CODE(0x0068d6a0, nfs::sweep47::Chassis_ComputeAckerman);
