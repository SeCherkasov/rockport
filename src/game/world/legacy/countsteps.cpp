#include "game/net/legacy/bitstream_units.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// CountSteps, zWorld.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}


}  // namespace

// 0x00732E40, 67 bytes. The whole steps in (+0x400 - +0x404) / [0x008B5E88]
// rounded up: the quotient (fild, fidiv) is stored as a float (fst) and
// truncated (_ftol 0x007C4B80); a truncation below the stored float gets
// the float at 0x0089096C added (mask 0x5 with `jp`: only less adds) and
// the result is truncated again (a tail jump). thiscall with no stack
// words, `ret`.
int NFS_THISCALL CountSteps_732e40(void* self) {
    const int span = At<int>(self, 0x400) - At<int>(self, 0x404);
    const long double quotient =
        static_cast<long double>(span) / NFS_OBJ(bitsPerStreamByte);
    volatile float stored = quotient;
    long double whole = ::nfs::math::IntegerConversion::ToInt32(quotient);
    if (whole < stored) {
        whole += NFS_OBJ(sharedUnitAndBaseInterface, .unity);
    }
    return ::nfs::math::IntegerConversion::ToInt32(whole);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00732e40, nfs::world::CountSteps_732e40);
NFS_DIAGNOSTIC_CODE(0x00732e40, nfs::world::CountSteps_732e40);
