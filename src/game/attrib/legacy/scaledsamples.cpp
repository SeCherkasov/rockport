#include "game/attrib/instances/attrib.h"

#include "core/hook.h"
#include "core/original.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void* DefaultValuePtr(unsigned);
}  // namespace nfs::attrib



// Traffic transmission shift-duration sample, retained at +0xF0.
// The Racer and Spline bodies now belong to their powertrain owners.
//
// The block begins with an attribute array header, so ArrayGetCount reads the
// element count straight off +0x02 (0x00452940 is `movzx eax,WORD PTR
// [ecx+0x2]` and nothing else) and the elements follow it at +0x08. The scale
// is not part of the array: it is another field of the same block, at +0x7C.
// What says the block is instance data rather than an array standing alone is
// its neighbour at 0x006A2A50, which reads a float at +0x70 of the very same
// pointer.
//
// An index at or past the element count is not an error. It falls back to the
// shared buffer of zeros -- the ordinary "an absent attribute reads as zero"
// of this subsystem -- and multiplies the scale by the word it holds. The
// comparison is `jae` at 0x006A2A24, so the index is unsigned.
//
// Convention: `this` in ecx, one stack argument, `ret 0x4`. The answer is
// whatever `fmul` left on the register stack: neither path has an `fstp`
// before its `ret` (0x006A2A2E and 0x006A2A41), so the value goes out at the
// full width of the coprocessor and the return type has to say so. Declared
// `float`, GCC would put a store and a reload in front of the return and hand
// the caller a number the original never produced.

namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x00452940, ours (array.cpp). Thiscall, no stack arguments, bare `ret`.

// 0x006269B0, ours. Cdecl, one stack argument, bare `ret`; the size is taken
// and never looked at.

}  // namespace

template <unsigned kBlockAt>
long double NFS_THISCALL ScaledSample(void* self, unsigned index) {
    void* const block = At<void*>(self, kBlockAt);
    const unsigned count = static_cast<const Array*>(block)->Count();

    const float scale = At<float>(block, 0x7c);
    if (index < count) {
        return static_cast<long double>(scale) *
               At<float>(block, kArrayHeaderSize + index * 4u);
    }

    void* const zero = DefaultValuePtr(4);
    return static_cast<long double>(scale) * At<float>(zero, 0);
}

template long double NFS_THISCALL ScaledSample<0xf0>(void*, unsigned);

}  // namespace nfs::attrib

NFS_BIND_CODE(0x006a2a10, nfs::attrib::ScaledSample<0xf0>);
NFS_DIAGNOSTIC_CODE(0x006a2a10, nfs::attrib::ScaledSample<0xf0>);
