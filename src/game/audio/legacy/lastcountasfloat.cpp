#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// LastCountAsFloat, zEAXSound.obj.

namespace nfs::audio {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

}  // namespace

// 0x004A1310. The last half-word but one of the array held at +0x08 of the
// subobject at +0x0C, one past itself and answered as a float. The count at
// +0x0C of that subobject is the number of half-words, and the original indexes
// `[edx+ecx*2-0x4]`, which is two entries back from the end.
//
// The answer in `al` is a bare one; the rest of `eax` is whatever the count
// left there, and that is why the type is a byte and not an int.
unsigned char NFS_THISCALL LastCountAsFloat_4a1310(const void* self, float* out) {
    const void* const holder = At<const void*>(self, 0xc);
    const unsigned count = At<unsigned short>(holder, 0xc);
    const unsigned short* const words = At<const unsigned short*>(holder, 0x8);
    *out = static_cast<float>(static_cast<int>(words[count - 2u]) + 1);
    return 1u;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004a1310, nfs::audio::LastCountAsFloat_4a1310);
NFS_DIAGNOSTIC_CODE(0x004a1310, nfs::audio::LastCountAsFloat_4a1310);
