#include "game/net/transport/socketrecordprefix.h"
#include "game/memory/allocation/network_heap.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// 0x00859BC0 -- take the next connection off a listening session and wrap it
// in a record of 0x124 bytes.
//
// The socket half of the work is 0x0084B0B0's, which src/game/net/transport/socket.cpp
// already holds: it answers with a session record of its own, or zero. What is
// here is only the wrapper -- the block, the clearing of it, and the copy of
// the peer address the accept filled in.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The two moves MSVC inlined here as `rep stos` and `rep movs`. Written as the
// instructions the original uses: at -O3 a loop becomes a call to memset or
// memcpy, and the original makes no call there.
inline void ZeroWords(void* destination, unsigned words) {
    void* to = destination;
    unsigned count = words;
    unsigned value = 0;
    __asm__ __volatile__("rep stosl"
                         : "+D"(to), "+c"(count), "+a"(value)
                         :
                         : "memory");
}

// The original splits the copy into whole words and then the odd bytes, and
// the two runs share their cursors. They share them here too.
inline void CopyBytes(void* destination, const void* source, unsigned size) {
    void* to = destination;
    const void* from = source;
    unsigned words = size >> 2;
    __asm__ __volatile__("rep movsl"
                         : "+D"(to), "+S"(from), "+c"(words)
                         :
                         : "memory");
    unsigned bytes = size & 3u;
    __asm__ __volatile__("rep movsb"
                         : "+D"(to), "+S"(from), "+c"(bytes)
                         :
                         : "memory");
}

// 0x0084B0B0, ours: accept, with three refusals of its own in front of it.
// 0x0078AF30, ours: a counted allocation.
// 0x0084AF40, the original's: give an accepted session back.

}  // namespace

// 0x00859BC0. cdecl, four stack arguments, plain `ret`.
//
// The second argument is a refusal and nothing else: the original answers zero
// the moment it is not zero, without looking at anything.
//
// The listener arrives by handle -- the argument is the address of the word
// that holds it -- and the address buffer and its length go straight through
// to 0x0084B0B0, which fills both in.
//
// The record is 0x124 bytes, cleared whole. The accepted session goes at
// +0x00, the peer address the accept wrote is copied to +0x108 for as many
// bytes as the length word came back holding, and the word at +0x118 is set to
// 0x14. An accept that succeeded and a block that could not be had is not left
// dangling: the session is closed before the null goes back.
void* AcceptIntoRecord_859bc0(void** listener, int refuse, void* address,
                              unsigned* length) {
    if (refuse != 0) {
        return nullptr;
    }

    void* const accepted = SocketRecordPrefix::Accept(
        static_cast<SocketRecordPrefix*>(*listener), address, reinterpret_cast<int*>(length));
    if (accepted == nullptr) {
        return nullptr;
    }

    void* const record = ::nfs::memory::AllocateNetworkBlock(0x124u);
    if (record == nullptr) {
        SocketRecordPrefix::Close(reinterpret_cast<SocketRecordPrefix*>(accepted));
        return nullptr;
    }

    ZeroWords(record, 0x49u);
    At<void*>(record, 0x0) = accepted;
    CopyBytes(static_cast<unsigned char*>(record) + 0x108, address, *length);
    At<unsigned>(record, 0x118) = 0x14;
    return record;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00859bc0, nfs::net::AcceptIntoRecord_859bc0);
NFS_DIAGNOSTIC_CODE(0x00859bc0, nfs::net::AcceptIntoRecord_859bc0);
