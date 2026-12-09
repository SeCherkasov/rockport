#include "game/math/legacy/native_leaves.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/math/sampling/average.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// Channel seeding, linear mapping and rounding leaves of zMisc.obj.

namespace nfs::math {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

inline unsigned char* Bytes(void* self, unsigned offset) {
    return static_cast<unsigned char*>(self) + offset;
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double Wide(float value) { return value; }



}  // namespace



// 0x00653EB0, tail jump into 0x00653B70, which takes the stack word off.
//
// Puts the error term back to nought, keeps the seed as the previous value
// and floods the integral sub-channel with it.
void NFS_THISCALL ResetChannel28_653eb0(void* self, float seed) {
    ::nfs::StoreWord(self, 0x7c, 0.0f);
    ::nfs::StoreWord(self, 0x80, seed);
    reinterpret_cast<Average*>(Bytes(self, 0x28))->Reset(__builtin_bit_cast(unsigned, seed));
}

// 0x00653ED0 -- the same for the derivative sub-channel at +0x50.
void NFS_THISCALL ResetChannel50_653ed0(void* self, float seed) {
    ::nfs::StoreWord(self, 0x7c, 0.0f);
    ::nfs::StoreWord(self, 0x80, seed);
    reinterpret_cast<Average*>(Bytes(self, 0x50))->Reset(__builtin_bit_cast(unsigned, seed));
}

// 0x00653F20, `ret 0x4` -- thiscall, one stack float.
//
// A straight line held in the object: slope at +0x00, offset at +0x04. The
// answer is left on the register stack in full width, which is why the return
// type is wide -- the original has nothing to round it with.


// 0x00654010, tail jump into _ftol -- cdecl, one stack float.
//
// The value scaled and shifted, then truncated. Both steps stay wide: the
// original hands the sum over to _ftol straight off the register stack.


}  // namespace nfs::math

NFS_BIND_CODE(0x00653eb0, nfs::math::ResetChannel28_653eb0);
NFS_DIAGNOSTIC_CODE(0x00653eb0, nfs::math::ResetChannel28_653eb0);
NFS_BIND_CODE(0x00653ed0, nfs::math::ResetChannel50_653ed0);
NFS_DIAGNOSTIC_CODE(0x00653ed0, nfs::math::ResetChannel50_653ed0);
NFS_BIND_CODE(0x00653f20, nfs::math::MapLinear_653f20);
NFS_DIAGNOSTIC_CODE(0x00653f20, nfs::math::MapLinear_653f20);
NFS_BIND_CODE(0x00654010, nfs::math::RoundScaled_654010);
NFS_DIAGNOSTIC_CODE(0x00654010, nfs::math::RoundScaled_654010);
