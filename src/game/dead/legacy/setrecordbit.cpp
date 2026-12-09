#include <bit>
#include "game/attrib/vehicle/junkman_slot_operations.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/legacy/nodetraits.h"
#include "game/stl/trees/tree.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
unsigned NFS_THISCALL ArrayGetCount(const Array* array);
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

}  // namespace

// Eight slots on the stack, seven of them filled from a getter and the eighth
// left at zero, then the whole block handed on. The zeroing is written out
// rather than left to an initialiser: at -O3 an initialiser over thirty-two
// bytes becomes a memset call, and the original makes no call there.
// The body ends on `call 0x67f800; add esp,0x8; pop; pop; add esp,0x20; ret`,
// so what that call answers is what the function answers -- 0x006840d4 reads
// eax back the instruction after the call.
int Gather_67f950(void* source) {
    using UseFn = int(void* source, const unsigned* slots);

    unsigned slots[8];
    slots[0] = 0;
    slots[1] = 0;
    slots[2] = 0;
    slots[3] = 0;
    slots[4] = 0;
    slots[5] = 0;
    slots[6] = 0;
    slots[7] = 0;

    for (int index = 0; index < 7; ++index) {
        slots[index] = std::bit_cast<unsigned>(::nfs::attrib::JunkmanSlotOperations::ReadMaxLevel(source, index));
    }
    return ::nfs::CodeAt<UseFn>(0x0067f800u)(source, slots);
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using ArrayGetCountFn = decltype(::nfs::attrib::ArrayGetCount);

// Two values out of two arrays under the same record, multiplied by a third
// field, and the answer divided into a fourth. Zero in the denominator is not
// an error and not a division: it answers zero, and only exact zero does --
// the comparison is `fucompp` with `test ah,0x44; jp`, which falls through
// only on equality, so a NaN denominator takes the divide.
//
// 0x008A9398 is 0.10471976, which is pi/30 -- revolutions per minute into
// radians per second.
float NFS_THISCALL Rate_6a1480(void* self, int index) {
    unsigned char* const record = static_cast<unsigned char*>(At<void*>(self, 0xf4));
    const unsigned outer = ::nfs::Named<ArrayGetCountFn>(&::nfs::attrib::ArrayGetCount)(
        reinterpret_cast<const attrib::Array*>(record + 0x40));
    const void* first;
    if (static_cast<unsigned>(index) >= outer) {
        first = attrib::DefaultValuePtr(4);
    } else {
        first = record + index * 4 + 0x48;
    }

    unsigned char* const again = static_cast<unsigned char*>(At<void*>(self, 0xf4));
    const float held = *static_cast<const float*>(first);
    const unsigned inner =
        ::nfs::Named<ArrayGetCountFn>(&::nfs::attrib::ArrayGetCount)(
            reinterpret_cast<const attrib::Array*>(again));
    const void* second;
    if (static_cast<unsigned>(index) >= inner) {
        second = attrib::DefaultValuePtr(4);
    } else {
        second = again + index * 4 + 0x8;
    }

    void* const source = At<void*>(self, 0xf4);
    const float divisor =
        At<float>(source, 0x80) * *static_cast<const float*>(second) * held;
    if (divisor == 0.0f) {
        return 0.0f;
    }
    return At<float>(At<void*>(self, 0xe0), 0x58) / divisor * 0.10471976f;
}

}  // namespace nfs::sweep47

NFS_BIND_CODE(0x0067f950, nfs::sweep47::Gather_67f950);
NFS_DIAGNOSTIC_CODE(0x0067f950, nfs::sweep47::Gather_67f950);
NFS_BIND_CODE(0x006a1480, nfs::sweep47::Rate_6a1480);
NFS_DIAGNOSTIC_CODE(0x006a1480, nfs::sweep47::Rate_6a1480);
