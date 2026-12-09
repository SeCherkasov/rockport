#include "core/hook.h"
#include "core/original.h"

// Small members of the world code (zWorld) with no caller left in the
// image, next to world/worldleaves.cpp: a two-field reset, iterator pairs
// and an indexed table read.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0074C640, 13 bytes. The word at +0x00 becomes 0 and the byte at +0x04
// becomes 0; answers this. thiscall, no stack words, `ret`.
void* NFS_THISCALL Reset_74c640(void* self) {
    At<unsigned>(self, 0x0) = 0;
    At<unsigned char>(self, 0x4) = 0;
    return self;
}

// 0x0074C6D0, 14 bytes. out[0] = the word at +0x00 of this (read first),
// out[1] = this; answers out. thiscall, one stack word, `ret 4`.
void** NFS_THISCALL Begin_74c6d0(void* self, void** out) {
    void* const first = At<void*>(self, 0x0);
    out[0] = first;
    out[1] = self;
    return out;
}

// 0x0074C6E0, 12 bytes. out[0] = out[1] = this; answers out. thiscall,
// one stack word, `ret 4`.
void** NFS_THISCALL End_74c6e0(void* self, void** out) {
    out[0] = self;
    out[1] = self;
    return out;
}

// 0x00758770, 15 bytes. The word `index` of the array the pointer at +0x0C
// holds. thiscall, one stack word, `ret 4`.
unsigned NFS_THISCALL Entry_758770(void* self, int index) {
    return At<unsigned*>(self, 0xc)[index];
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0074c640, nfs::world::Reset_74c640);
NFS_DIAGNOSTIC_CODE(0x0074c640, nfs::world::Reset_74c640);
NFS_BIND_CODE(0x0074c6d0, nfs::world::Begin_74c6d0);
NFS_DIAGNOSTIC_CODE(0x0074c6d0, nfs::world::Begin_74c6d0);
NFS_BIND_CODE(0x0074c6e0, nfs::world::End_74c6e0);
NFS_DIAGNOSTIC_CODE(0x0074c6e0, nfs::world::End_74c6e0);
NFS_BIND_CODE(0x00758770, nfs::world::Entry_758770);
NFS_DIAGNOSTIC_CODE(0x00758770, nfs::world::Entry_758770);
