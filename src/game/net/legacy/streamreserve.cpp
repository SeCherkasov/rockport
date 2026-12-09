#include "game/memory/allocation/heap.h"
#include "game/memory/allocation/network_heap.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net



// 0x00851850 -- make room in the outgoing stream buffer for one more record.
//
// The buffer lives in the object, and the object does not arrive on the stack:
// the first thing the function does is `mov edi,DWORD PTR [ebx+0x70]` without
// ever having written ebx. Its one caller, 0x008521B0, holds the object there
// across the call. That is not something a C++ declaration can say, so the
// body is reached through the ebx thunk in src/core/preserve.h.
//
// Two words do come on the stack, both plain `ret`, so cdecl:
//
//     +0x64   how many bytes are written
//     +0x68   how many bytes have been handed out
//     +0x6C   how many bytes the block holds
//     +0x70   the block
//
// An empty object -- no block at all -- is the short path: the counters go to
// zero, the capacity becomes the first argument, one block of that size is
// taken, and the answer is the first argument. Note that the answer is
// computed from the fields and not from the argument, and that the counter it
// subtracts is read before the block pointer is stored; both are written out
// the same way here, because the allocator is entitled to have run reentrantly.
//
// Otherwise the front of the buffer is compacted first. Records carry their
// own length as four big-endian bytes at +8, and the walk adds them up until
// it reaches the handed-out mark; overshooting it backs the last step out
// again. Everything from there on slides down to the base and both counters
// drop by the same amount.
//
// The block only grows when the first argument does not fit in what is left.
// The new size is what is written plus both arguments -- the second is slack
// the caller asks for beyond the record itself -- and a failed allocation
// leaves everything as it was and answers zero, which is what the caller sees
// as "no room". The copy across is the whole written prefix, dwords then a
// byte tail, exactly as MSVC expanded it.

namespace nfs::net {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// 0x0078AF30 -- cdecl, one argument; the band's allocator.
// 0x0078AF60 -- cdecl, one argument; its matching free.

}  // namespace

int ReserveStreamSpaceBody(void* self, int wanted, int slack) {
    unsigned char* const block =
        static_cast<unsigned char*>(At<void*>(self, 0x70));

    if (block == nullptr) {
        At<int>(self, 0x64) = 0;
        At<int>(self, 0x68) = 0;
        At<int>(self, 0x6c) = wanted;
        void* const fresh = ::nfs::memory::AllocateNetworkBlock(static_cast<unsigned>(wanted));
        const int written = At<int>(self, 0x64);
        At<void*>(self, 0x70) = fresh;
        return At<int>(self, 0x6c) - written;
    }

    const int mark = At<int>(self, 0x68);
    int cursor = 0;
    int step = 0;
    if (cursor < mark) {
        do {
            // Four bytes at +8 of the record, most significant first.
            step = (static_cast<int>(block[cursor + 8]) << 24) |
                   (static_cast<int>(block[cursor + 9]) << 16) |
                   (static_cast<int>(block[cursor + 10]) << 8) |
                   static_cast<int>(block[cursor + 11]);
            cursor += step;
        } while (cursor < mark);
    }
    if (cursor > mark) {
        cursor -= step;
    }

    if (cursor > 0) {
        const int remaining = At<int>(self, 0x64) - cursor;
        ::nfs::CopyBlock(block, block + cursor,
                         static_cast<unsigned>(remaining));
        At<int>(self, 0x64) -= cursor;
        At<int>(self, 0x68) -= cursor;
    }

    const int written = At<int>(self, 0x64);
    if (wanted > At<int>(self, 0x6c) - written) {
        void* const grown =
            ::nfs::memory::AllocateNetworkBlock(static_cast<unsigned>(written + wanted + slack));
        if (grown == nullptr) {
            return 0;
        }
        ::nfs::CopyBlock(grown, At<void*>(self, 0x70),
                         static_cast<unsigned>(At<int>(self, 0x64)));
        ::nfs::memory::HeapFree(At<void*>(self, 0x70));
        At<void*>(self, 0x70) = grown;
        At<int>(self, 0x6c) = At<int>(self, 0x64) + wanted + slack;
    }

    return At<int>(self, 0x6c) - written;
}

NFS_TAKE_EBX_CDECL_R(2, int, ReserveStreamSpace_851850,
                     (int /* wanted */, int /* slack */),
                     ReserveStreamSpaceBody)

}  // namespace nfs::net

NFS_BIND_CODE(0x00851850, nfs::net::ReserveStreamSpace_851850);
NFS_DIAGNOSTIC_CODE(0x00851850, nfs::net::ReserveStreamSpace_851850);
