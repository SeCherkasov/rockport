#include "core/hook.h"
#include "core/original.h"

// The byte at +0x18 of the car sound objects built on table 0x008985D0,
// which the entering slots (Enter_4e60a0, Open_4e62d0 in
// audio/eaxsound2helpers3.cpp and 6.cpp) set once their states are made.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x004D95D0, 7 bytes. vtable 0x008985D0 slots 30 and 86. Only sets the
// byte +0x18; the argument is not read. Thiscall, one stack word,
// `ret 0x4`.
void NFS_THISCALL MarkEntered_4d95d0(void* self, unsigned unused) {
    static_cast<void>(unused);
    At<unsigned char>(self, 0x18) = 1u;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004d95d0, nfs::audio::MarkEntered_4d95d0);
NFS_DIAGNOSTIC_CODE(0x004d95d0, nfs::audio::MarkEntered_4d95d0);
