#include "game/net/sessions/online_manager_storage.h"
#include "game/net/transport/session_packet_dispatcher.h"
#include "game/memory/runtime_memory.h"
#include "game/net/legacy/bitstreamrecord.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int TakeFragment_792300(void* wire, void* list);
void PackQueuedBitBlocks_794420(void* writer, void* list);
void SplitStreamIntoPackets_794180(int channel, void* source, void* list);
}  // namespace nfs::net
namespace nfs::world {
void NFS_THISCALL Dispatch_758e90(void* self, void* stream);
}  // namespace nfs::world



// 0x007A0D10 -- take one wire buffer apart into the per-slot fragment ring,
// and when the ring is complete, decode it, hand the result to the collector at
// 0x009B0FA0, and dispatch whatever the decoder produced.
//
// cdecl, plain `ret`, two stack arguments: the buffer and a slot number. The
// slot number indexes a four-entry table of ring heads at 0x009B9D3C, and the
// four are written out one address at a time here because that is how the
// original writes them -- as four separate absolute stores, not as a loop.
//
// -- the SEH frame ---------------------------------------------------------
//
// The original opens with the MSVC exception prologue -- `push -1`, the scope
// table at 0x0088293B, the old `fs:0` -- and writes a try level of nought
// before the last call. That frame exists to destroy the 1032-byte local when
// an exception unwinds through, and it is not reproduced: the module is built
// `-fno-exceptions` and there is no unwinder beside the game.
//
// Omitting it is safe here only because nothing on the path can throw. The
// callees are 0x00792300 (ours), the allocator thunks 0x00652AD0/0x00652B00 --
// plain malloc and free, which answer null rather than throw, and the body
// checks for null right there -- and four ordinary functions of the same
// subsystem. Leaving the frame out means this function is simply not on the
// `fs:0` chain; an exception raised below would find the next handler instead
// of ours, and would skip a local whose destructor the normal path does not run
// either.
//
// -- the one-time clear ----------------------------------------------------
//
// A byte at 0x00905E19 holding 1 means the table has never been used. The four
// heads are then zeroed and the byte cleared -- and the clear happens *between*
// the third and the fourth store, which is why the order is written out here
// rather than tidied.
//
// -- the ring --------------------------------------------------------------
//
// The head is an eight-byte node allocated on demand and linked to itself, so
// an empty ring is a node whose two links point at it. 0x00792300 adds the
// buffer's fragment to it and answers 1 in al when the ring is complete; the
// original tests `cmp al,1`, a byte comparison, and so does this.
//
// On completion:
//
//   0x00794420(&work, ring)          fill the 1032-byte local from the ring
//   0x00758E90(work) on 0x009B0FA0  `ret 4`, thiscall -- hand it over
//   free the whole ring, node by node, and clear the table slot
//   0x00794180(7, &work, list)       produce a list of results
//   for each result: 0x0079FEB0(slot, 7, result + 0x0C, 1), then free it
//
// The unlinking in both loops reads the *head's* forward link afresh each time
// rather than trusting the node in hand, and that is kept: it is what makes the
// loop safe against a callee that touched the list.
//
// The local list head is two pointers that start out pointing at themselves,
// so an empty answer ends the loop before it begins.
//
// The 0x40C-byte local has its first byte and its two words at +0x400 and
// +0x404 cleared before use; +0x404 is cleared twice by the original and once
// here, the second store being to the same word with the same value. The byte
// at +0x408, at the very top of the original's frame, is set to 1 first; it is
// a field of the local, not a frame record: 0x00794420 stores 1 there itself
// (0x00794440), and with a 0x408-byte local that store landed on the saved ebx.

namespace nfs::net {
namespace {

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline void* Allocate(unsigned size) {
    return ::nfs::memory::runtime::Allocate(size);
}

inline void Release(void* block) {
    ::nfs::memory::runtime::Release(block);
}

// The table of four ring heads. The slot is a variable, so the base has to
// survive as a base; the barrier keeps GCC from folding it away with a
// constant slot it might one day prove.
inline void** RingTable() {
    void** table = reinterpret_cast<void**>(NFS_AT(bss_009B9D3C));
    __asm__("" : "+r"(table));
    return table;
}

}  // namespace

void SessionPacketDispatcher::DrainSecondaryFragments(BitStreamRecord* buffer,
                                                      unsigned slot) {
    if (Global<unsigned char>(NFS_AT(data_00905E19)) == 1) {
        NFS_OBJ(bss_009B9D3C) = 0;
        NFS_OBJ(bss_009B9D40) = 0;
        NFS_OBJ(bss_009B9D44) = 0;
        Global<unsigned char>(NFS_AT(data_00905E19)) = 0;
        Global<unsigned>(NFS_AT(bss_009B9D48)) = 0;
    }

    void** const table = RingTable();

    if (table[slot] == nullptr) {
        void** node = static_cast<void**>(Allocate(8));
        if (node != nullptr) {
            node[0] = node;
            node[1] = node;
        }
        table[slot] = node;
    }

    const int complete =
        ::nfs::Named<int(void*, void*)>(&::nfs::net::TakeFragment_792300)(buffer, table[slot]);
    if (static_cast<unsigned char>(complete) != 1) {
        return;
    }

    void* local[2];
    BitStreamRecord work;

    work.payload[0] = 0;
    work.field_400 = 0;
    work.field_404 = 0;
    work.field_408 = 1;

    ::nfs::Named<void(void*, void*)>(&::nfs::net::PackQueuedBitBlocks_794420)(&work, table[slot]);
    ::nfs::Named<void NFS_THISCALL(void*, void*)>(&::nfs::world::Dispatch_758e90)(
        reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)), &work);

    void** ring = static_cast<void**>(table[slot]);
    if (ring != nullptr) {
        void** node = static_cast<void**>(ring[0]);
        while (node != ring) {
            void** next = static_cast<void**>(node[0]);
            void** previous = static_cast<void**>(node[1]);
            previous[0] = next;
            next[1] = previous;
            Release(node);
            node = static_cast<void**>(ring[0]);
        }
        Release(ring);
    }

    // The slot is cleared first, then the local head is linked to itself --
    // the original's order.
    table[slot] = nullptr;
    local[0] = &local[0];
    local[1] = &local[0];

    ::nfs::Named<void(int, void*, void*)>(&::nfs::net::SplitStreamIntoPackets_794180)(7, &work, &local[0]);

    void** node = static_cast<void**>(local[0]);
    while (node != reinterpret_cast<void**>(&local[0])) {
        ::nfs::CodeAt<void(unsigned, int, void*, int)>(0x0079feb0u)(
            slot, 7, reinterpret_cast<unsigned char*>(node) + 0x0c, 1);

        void** first = static_cast<void**>(local[0]);
        void** next = static_cast<void**>(first[0]);
        void** previous = static_cast<void**>(first[1]);
        previous[0] = next;
        next[1] = previous;

        if (node != nullptr) {
            Release(node);
        }
        node = static_cast<void**>(local[0]);
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007a0d10, nfs::net::SessionPacketDispatcher::DrainSecondaryFragments);
NFS_DIAGNOSTIC_CODE(0x007a0d10, nfs::net::SessionPacketDispatcher::DrainSecondaryFragments);
