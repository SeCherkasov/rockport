#include "core/hook.h"
#include "core/original.h"

// Assignment of a two-word pair whose second word is a float: the first
// word moves as a word, the second through the coprocessor (`fld`/`fstp`),
// which quiets a signalling NaN, so it goes through the coprocessor here
// too. Both sources are read before either destination word is written,
// as in the original. No reference to either body is left in the image;
// placed with the math by content.

namespace nfs::math {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline void AssignPair(void* destination, const void* source) {
    void* const from = const_cast<void*>(source);
    long double second = At<float>(from, 0x4);
    __asm__("" : "+t"(second));
    const unsigned first = At<unsigned>(from, 0x0);
    At<float>(destination, 0x4) = static_cast<float>(second);
    At<unsigned>(destination, 0x0) = first;
}

}  // namespace

// 0x004AA7E0, 19 bytes. Copies the pair `*source` to `*destination` and
// answers the destination (left in eax). Cdecl, bare `ret`.
void* AssignPair_4aa7e0(void* destination, const void* source) {
    AssignPair(destination, source);
    return destination;
}

// 0x004AA900, 19 bytes. The same as a member: copies `*source` into the
// object and answers the object. Thiscall, `ret 0x4`.
void* NFS_THISCALL Assign_4aa900(void* self, const void* source) {
    AssignPair(self, source);
    return self;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x004aa7e0, nfs::math::AssignPair_4aa7e0);
NFS_DIAGNOSTIC_CODE(0x004aa7e0, nfs::math::AssignPair_4aa7e0);
NFS_BIND_CODE(0x004aa900, nfs::math::Assign_4aa900);
NFS_DIAGNOSTIC_CODE(0x004aa900, nfs::math::Assign_4aa900);
