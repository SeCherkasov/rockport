#include "core/hook.h"
#include "core/original.h"
#include "game/net/legacy/cwebofferug2.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net



// A reply front of the network library, called by 0x00533340 on its
// member at +0x2C and returned from there as that caller's own answer.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x00791780 (net/construct.cpp) and 0x00791700
// (net/lib00helpers.cpp): thiscall, no stack words, plain `ret`. Whatever
// they leave in eax is passed on.
using Reply793980Fn = unsigned NFS_THISCALL(void* self);

}  // namespace

// 0x00793980, 28 bytes. With the word at +0x04 zero, answers it (0).
// Otherwise a tail jump on the same ecx: to 0x00791780 when the byte at
// +0xF0 is set, else to 0x00791700. thiscall, no stack words, `ret`.
unsigned NFS_THISCALL Reply_793980(void* self) {
    auto* const obj = static_cast<CWebOfferUG2*>(self);
    const unsigned channel = At<unsigned>(self, 0x4);
    if (channel == 0) {
        return channel;
    }
    if (obj->field_f0 != 0) {
        return ::nfs::CodeAt<Reply793980Fn>(0x00791780u)(self);
    }
    return ::nfs::CodeAt<Reply793980Fn>(0x00791700u)(self);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00793980, nfs::net::Reply_793980);
NFS_DIAGNOSTIC_CODE(0x00793980, nfs::net::Reply_793980);
