#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Floor of a float through the CRT's truncation.

namespace nfs::world {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}


}  // namespace

// 0x005C8180, 35 bytes. Floor: truncates through _ftol, loads the integer
// back and subtracts the 1.0 at 0x0089096C only when it came out above the
// argument (`fcom`, `test ah,0x41; jne` skips on below, equal and
// unordered). The result stays on the register stack. Called by 0x0076D3E0,
// 0x0076D4C0 (world/strengthwindow.cpp) and 0x0076D560. cdecl, `ret`.
long double Floor_5c8180(float value) {
    long double whole = ::nfs::math::IntegerConversion::ToInt32FromFloat(static_cast<float>(value));
    if (whole > value) {
        whole -= Global<const float>(NFS_AT(sharedUnitAndBaseInterface));
    }
    return whole;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x005c8180, nfs::world::Floor_5c8180);
NFS_DIAGNOSTIC_CODE(0x005c8180, nfs::world::Floor_5c8180);
