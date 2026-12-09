#include "core/hook.h"
#include "core/original.h"
#include "game/message/original_data/objects.h"

// An unreferenced CARP leaf: it adds one (four-character tag, resolver)
// pair to the resolver vector at 0x0091DDC0 that CARP::InitResolvers
// (0x005D79B0) fills with its seven pairs and sorts. Placed with the CARP
// code of message.

namespace nfs::message {

// 0x005D77C0 -- push_back of an eight-byte pair into the vector. Thiscall,
// one word (the pair's address), `ret 0x4`.
using Push5d7980Fn = void NFS_THISCALL(void* vector, const void* pair);

// 0x005D7980, 37 bytes. The tag and the resolver laid down as a pair on
// the stack and pushed onto the vector at 0x0091DDC0; the vector is not
// sorted again. Cdecl, `ret`.
void AddResolver_5d7980(unsigned tag, unsigned resolver) {
    unsigned pair[2];
    pair[0] = tag;
    pair[1] = resolver;
    ::nfs::CodeAt<Push5d7980Fn>(0x005d77c0u)(
        reinterpret_cast<void*>(NFS_AT(bss_0091DDC0)), pair);
}

}  // namespace nfs::message

NFS_BIND_CODE(0x005d7980, nfs::message::AddResolver_5d7980);
NFS_DIAGNOSTIC_CODE(0x005d7980, nfs::message::AddResolver_5d7980);
