#include "game/array/element_lifetime.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void NFS_THISCALL QuickSpline_FixupEndpoints(void* self);
void NFS_THISCALL TakeFourControlPoints_649660(void* self, void* taken, int first);
}  // namespace nfs::math
namespace nfs::sweep06 {
}  // namespace nfs::sweep06



// Bodies of zMisc.obj that have no file of their own yet.

// x87 bodies of zMisc.obj.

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

// _ftol at 0x007C4B80 takes its operand in st(0) and answers in edx:eax;
// only the low word is used here. Same helper as attrib/recordconstruct.cpp.


}  // namespace

// 0x006497B0, 230 bytes. Evaluates the spline at a parameter into *out
// (four words) and answers out. Pending endpoints (+0x18) are fixed first
// (0x00649380) and the flag cleared; with no keys (+0x1E) *out is zeroed.
// Otherwise the parameter goes through 0x006495F0 (answer taken wide from
// st(0)), is floored wide (_ftol, then `fild` and 1.0 at 0x0089096C taken
// off when the integer is strictly above: `test ah,0x41` + `jne` at
// 0x0064980D), and the key index is _ftol of the floor; the fraction is
// the wide difference rounded (`fstp` at 0x00649826). A looping spline
// (+0x4 == 2) with the index below zero or not below keys - 1 gathers
// four wrapped keys into a 16-byte aligned local (four 16-byte entries
// built by 0x00404DB0 with 0x00402310, then 0x00649660 from index - 1);
// otherwise the keys at +0x24 from index - 1 are used in place. Both end
// in 0x00649590. The parameter is handed on as its raw word (`push eax`).
// Thiscall, `ret 0xc`.
using Evaluate6497b0FixupFn = void NFS_THISCALL(void* self);
using Evaluate6497b0ParameterFn = long double NFS_THISCALL(void* self,
                                                           unsigned value);
using Evaluate6497b0EntryFn = void NFS_THISCALL(void* self);
using Evaluate6497b0TakeFn = void NFS_THISCALL(void* self, void* taken,
                                               int first);
using Evaluate6497b0CubicFn = void NFS_THISCALL(void* self, void* out,
                                                unsigned fraction,
                                                unsigned index,
                                                const void* keys);

void* NFS_THISCALL Evaluate_6497b0(void* self, unsigned* out, unsigned value,
                                   unsigned index) {
    if (At<unsigned char>(self, 0x18) != 0) {
        ::nfs::Named<Evaluate6497b0FixupFn>(&::nfs::math::QuickSpline_FixupEndpoints)(self);
        At<unsigned char>(self, 0x18) = 0;
    }
    if (At<unsigned short>(self, 0x1e) == 0) {
        out[0] = 0;
        out[1] = 0;
        out[2] = 0;
        out[3] = 0;
        return out;
    }
    const long double parameter =
        ::nfs::CodeAt<Evaluate6497b0ParameterFn>(0x006495f0u)(self, value);
    long double floor = ::nfs::math::IntegerConversion::ToInt32(parameter);
    if (floor > parameter) {
        floor -= NFS_OBJ(sharedUnitAndBaseInterface, .unity);
    }
    const int key = ::nfs::math::IntegerConversion::ToInt32(floor);
    const unsigned fraction =
        std::bit_cast<unsigned>(static_cast<float>(parameter - floor));
    if (At<int>(self, 0x4) == 2 &&
        (key < 0 || key >= static_cast<int>(At<unsigned short>(self, 0x1e)) -
                                1)) {
        alignas(16) unsigned char taken[0x40];
        ::nfs::array::ForEachStridedElement(
            taken, 0x10u, 4,
            ::nfs::array::LeaveElementUninitialized);
        ::nfs::Named<Evaluate6497b0TakeFn>(&::nfs::math::TakeFourControlPoints_649660)(self, taken,
                                                         key - 1);
        ::nfs::CodeAt<Evaluate6497b0CubicFn>(0x00649590u)(self, out, fraction,
                                                          index, taken);
        return out;
    }
    const unsigned char* const keys =
        At<const unsigned char*>(self, 0x24) +
        (static_cast<unsigned>(key) << 4) - 0x10;
    ::nfs::CodeAt<Evaluate6497b0CubicFn>(0x00649590u)(self, out, fraction,
                                                      index, keys);
    return out;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x006497b0, nfs::math::Evaluate_6497b0);
NFS_DIAGNOSTIC_CODE(0x006497b0, nfs::math::Evaluate_6497b0);
