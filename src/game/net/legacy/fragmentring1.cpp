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


// 0x007A06B0 -- the channel-1 twin of 0x007A0D10 (`net/fragmentring.cpp`).
// It takes one wire buffer apart into a per-slot fragment ring and, once the
// ring is complete, decodes it, reads a leading word out of the decoded
// stream, hands both to the collector at 0x009B0FA0, and dispatches whatever
// 0x00794180 produced.
//
// cdecl, plain `ret` at 0x007A0881, two stack arguments: the buffer at
// [esp+0x430] and a slot number at [esp+0x434] (the original keeps the slot in
// edi for the whole body). The slot indexes a four-entry table of ring heads
// at 0x009B9D2C -- the twin uses 0x009B9D3C -- and the four heads are written
// one absolute address at a time because that is how the original writes them,
// with the "never used" byte at 0x00905E18 cleared between the third store and
// the fourth (0x007A06E9).
//
// -- the SEH frame ---------------------------------------------------------
//
// The original opens with the MSVC exception prologue -- `push -1`, the scope
// table at 0x008828FB, the old `fs:0` -- and lowers the try level to nought at
// 0x007A0807, before the last call. That frame exists to destroy the
// 1032-byte local when an exception unwinds through, and it is not reproduced:
// the module is built `-fno-exceptions` and there is no unwinder beside the
// game. Nothing on this path can throw -- the allocator thunks 0x00652AD0 and
// 0x00652B00 are plain malloc and free, which answer null rather than throw --
// so leaving the frame out only means this function is not on the `fs:0`
// chain.
//
// The byte at the top of the frame set to 1 at 0x007A0742, and the two words
// at 0x007A075A and 0x007A0761, are the compiler's own record that the local
// was constructed. The word at work+0x404 is genuinely cleared twice by the
// original (0x007A0761 and again at 0x007A080E, same value); the rest of that
// bookkeeping is not reproduced.
//
// -- the ring --------------------------------------------------------------
//
// The head is an eight-byte node allocated on demand and linked to itself, so
// an empty ring is a node whose two links point at it. 0x00792300 adds the
// buffer's fragment and answers 1 in al when the ring is complete; the
// original tests `cmp al,1`, a byte comparison, and so does this.
//
// On completion:
//
//   0x00794420(&work, ring)            fill the 1032-byte local from the ring
//   0x0078A3A0(&work, &value, 0x20)    read the leading word out of it
//   0x00761A80(value, work) on 0x009B0FA0   `ret 8`, thiscall -- hand it over
//   free the whole ring, node by node, and clear the table slot
//   0x00794180(1, &work, list)         produce a list of results
//   for each result: 0x0079FEB0(slot, 1, result + 0x0C, 1), then free it
//
// The unlinking in both loops reads the *head's* forward link afresh each time
// rather than trusting the node in hand, and that is kept.
//
// -- the scan that goes nowhere ---------------------------------------------
//
// Between the read and the hand-over the original walks the records at
// 0x009B4254 in steps of 0x1C up to 0x009B42A8, looking for the one whose word
// equals the slot (0x007A0784..0x007A079C) -- the same table and the same
// stride as `SessionPacketDispatcher::ApplyPeerState`. The answer is left in eax and eax is overwritten
// two instructions later by `lea eax,[esp+0x18]`; the loop reads memory and
// writes none, so it is dead. It is recorded here and not reproduced: written
// out it would be deleted by the compiler anyway.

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
    void** table = reinterpret_cast<void**>(NFS_AT(bss_009B9D2C));
    __asm__("" : "+r"(table));
    return table;
}

}  // namespace

void SessionPacketDispatcher::DrainPrimaryFragments(BitStreamRecord* buffer,
                                                    unsigned slot) {
    if (NFS_OBJ(data_00905E18) == 1) {
        NFS_OBJ(bss_009B9D2C) = 0;
        NFS_OBJ(bss_009B9D30) = 0;
        NFS_OBJ(bss_009B9D34) = 0;
        NFS_OBJ(data_00905E18) = 0;
        NFS_OBJ(bss_009B9D38) = 0;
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
    unsigned value;
    BitStreamRecord work;

    work.payload[0] = 0;
    work.field_400 = 0;
    work.field_404 = 0;
    work.field_408 = 1;

    ::nfs::Named<void(void*, void*)>(&::nfs::net::PackQueuedBitBlocks_794420)(&work, table[slot]);

    value = 0;
    ::nfs::net::BitStreamRecord::Read(
        &work, &value, 0x20);

    ::nfs::CodeAt<void NFS_THISCALL(void*, unsigned, void*)>(0x00761a80u)(
        reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)), value, &work);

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
    // the original's order at 0x007A07EC.
    table[slot] = nullptr;
    local[0] = &local[0];
    local[1] = &local[0];

    ::nfs::Named<void(int, void*, void*)>(&::nfs::net::SplitStreamIntoPackets_794180)(1, &work, &local[0]);

    void** node = static_cast<void**>(local[0]);
    while (node != reinterpret_cast<void**>(&local[0])) {
        ::nfs::CodeAt<void(unsigned, int, void*, int)>(0x0079feb0u)(
            slot, 1, reinterpret_cast<unsigned char*>(node) + 0x0c, 1);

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

NFS_BIND_CODE(0x007a06b0, nfs::net::SessionPacketDispatcher::DrainPrimaryFragments);
NFS_DIAGNOSTIC_CODE(0x007a06b0, nfs::net::SessionPacketDispatcher::DrainPrimaryFragments);
