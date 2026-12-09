#include "game/message/events/arena_storage.h"
#include "core/hook.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "core/original.h"

namespace nfs::shape7 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// The object is destroyed and, if the caller asked for it, the room it took is
// added to a running total. The original reads `this` out of ecx again after
// the call, which works only because the target happens to leave the register
// alone; keeping it in a local of our own does not depend on that.
template <unsigned Target, auto Counter>
void* NFS_THISCALL DestroyAndAccount(void* self, unsigned flags) {
    CodeAt<void NFS_THISCALL(void*)>(Target)(self);
    if ((flags & 1u) != 0u) {
        *reinterpret_cast<unsigned*>(Counter.Address()) += At<unsigned>(self, 4);
    }
    return self;
}

}  // namespace nfs::shape7

namespace {

NFS_BIND_CODE(0x0062bc20, nfs::shape7::DestroyAndAccount<0x621590u, ::nfs::message::kEventArenaRetirement>);
NFS_DIAGNOSTIC_CODE(0x0062bc20, nfs::shape7::DestroyAndAccount<0x621590u, ::nfs::message::kEventArenaRetirement>);
NFS_BIND_CODE(0x0062bf50, nfs::shape7::DestroyAndAccount<0x621840u, ::nfs::message::kEventArenaRetirement>);
NFS_DIAGNOSTIC_CODE(0x0062bf50, nfs::shape7::DestroyAndAccount<0x621840u, ::nfs::message::kEventArenaRetirement>);
NFS_BIND_CODE(0x0062c0d0, nfs::shape7::DestroyAndAccount<0x621930u, ::nfs::message::kEventArenaRetirement>);
NFS_DIAGNOSTIC_CODE(0x0062c0d0, nfs::shape7::DestroyAndAccount<0x621930u, ::nfs::message::kEventArenaRetirement>);
NFS_BIND_CODE(0x0062dde0, nfs::shape7::DestroyAndAccount<0x622d20u, ::nfs::message::kEventArenaRetirement>);
NFS_DIAGNOSTIC_CODE(0x0062dde0, nfs::shape7::DestroyAndAccount<0x622d20u, ::nfs::message::kEventArenaRetirement>);
NFS_BIND_CODE(0x006317e0, nfs::shape7::DestroyAndAccount<0x6253f0u, ::nfs::message::kEventArenaRetirement>);
NFS_DIAGNOSTIC_CODE(0x006317e0, nfs::shape7::DestroyAndAccount<0x6253f0u, ::nfs::message::kEventArenaRetirement>);
NFS_BIND_CODE(0x00638c60, nfs::shape7::DestroyAndAccount<0x62d290u, ::nfs::message::kEventArenaRetirement>);
NFS_DIAGNOSTIC_CODE(0x00638c60, nfs::shape7::DestroyAndAccount<0x62d290u, ::nfs::message::kEventArenaRetirement>);

}  // namespace
