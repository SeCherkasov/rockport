#include "core/hook.h"
#include "core/original.h"

// A word read off a record handed over in a register. It sits between two
// net bodies that also take their record in a register, net/peeraddress.cpp
// (0x00863B20) and net/fetchbuffer.cpp (0x00863BA0); which record +0x1FC
// belongs to is not known, nothing in the image reaches this body.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00863B90, 7 bytes. The word at +0x1FC of the record in eax
// (`mov eax,[eax+0x1fc]`), nothing on the stack, bare `ret`. eax is the only
// input and it is read before it is written; regparm(3) puts the first
// argument there. Nothing calls it and no table holds it, so eax is proven
// by the body alone.
unsigned NFS_REGPARM3 ReadWord1fc_863b90(void* record) {
    return At<unsigned>(record, 0x1fc);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00863b90, nfs::net::ReadWord1fc_863b90);
NFS_DIAGNOSTIC_CODE(0x00863b90, nfs::net::ReadWord1fc_863b90);
