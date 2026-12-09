#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void NFS_THISCALL Advance_7f8286(void* self);
}  // namespace nfs::audio



// The movie player's clock (the 0x14-byte counter 0x007F8286 advances:
// last tick at +0x00, the 64-bit count at +0x08, the scale at +0x10).
// Belongs next to audio/clockadvance.cpp.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007F8286, Advance_7f8286 (audio/clockadvance.cpp): thiscall, no stack
// words, nothing read back.
using Advance7f830dFn = void NFS_THISCALL(void* self);

// 0x007F830D, 13 bytes. Advances the clock (0x007F8286) and answers the
// low word of its count at +0x08. No reference is left in the image; it is
// placed by its callee. Thiscall, `ret`.
unsigned NFS_THISCALL Now_7f830d(void* self) {
    ::nfs::Named<Advance7f830dFn>(&::nfs::audio::Advance_7f8286)(self);
    return At<unsigned>(self, 0x8);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x007f830d, nfs::audio::Now_7f830d);
NFS_DIAGNOSTIC_CODE(0x007f830d, nfs::audio::Now_7f830d);
