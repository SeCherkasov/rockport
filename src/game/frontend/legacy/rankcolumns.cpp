#include "game/race/session/session_race_settings.h"
#include "game/memory/pools/pooled_list_nodes.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// 0x005A4050, 387 bytes, cdecl, bare `ret` -- no incoming frame slot is read,
// so it takes nothing. Nobody calls it directly in the image (`after-padding`
// seed); it is reached through a table. Nothing is answered.
//
// The head aligns the frame (`and esp,0xFFFFFFF8`) and opens MSVC's exception
// frame; the writes to [esp+0x24] at 0x005A40A0 and 0x005A4195 are its state
// word. The module is built `-fno-exceptions` and none of that is reproduced.
//
// What is left is one pass over the racer records with a list on the stack.
// The list is MSVC's own: a sentinel of two dwords at [esp+0x10] and
// [esp+0x14] pointing at itself (0x005A4077, 0x005A407B), and nodes of three
// dwords -- next, prev, value -- taken from PooledListNodes::Allocate and given back to
// PooledListNodes::Release.
//
// How many records there are is the sum of the four counters at 0x00904FDC,
// 0x00904FE0, 0x00904FE4 and 0x00904FE8, and the original re-reads and re-adds
// all four at the bottom of every turn (0x005A40EA..0x005A4106), so a counter
// moved by the allocator is seen. Record i stands at [0x0091CF90] + 0x570 +
// i*0xC0, its +0xA0 is cleared as it goes in, and the node's value slot is set
// only when the allocation answered (0x005A40CE); the four link writes that
// follow go through the pointer either way. That null is one a branch proves,
// so it is carried through nfs::Opaque -- see the rule in docs/RULES.md.
//
// Then, for every column from 1 up to [0x00904FD8] clamped to 0xB
// (0x005A4120..0x005A4135), the column number is published in 0x0091CF98, the
// list is sorted by 0x00462830 with the comparator at 0x0056E930 -- which is
// what reads that global -- and the sorted order is written back: place `n`
// into value+0x7C+column*4, and the winner's +0xA0 counted up. The `cmp eax,1`
// at 0x005A4160 stands above three instructions that leave the flags alone and
// is read by the `jne` at 0x005A4170; that is the "first place" test.
//
// The tail unlinks and frees every node one at a time, re-reading the head
// after each free (0x005A41B2).

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

struct Node {
    Node* next;
    Node* prev;
    void* value;
};

// 0x00466410: ours, nfs::memory::PooledListNodes::Allocate. cdecl, nothing.

// 0x00466440: ours, nfs::memory::PooledListNodes::Release. cdecl, one word.

// 0x00462830: the bubble sort over a circular list. thiscall, `ret 4`, and
// the word is a cdecl comparator over two nodes. Still the original's.
using SortFn = void NFS_THISCALL(void* head, void* compare);

using RaceSettings = ::nfs::race::SessionRaceSettings;
constexpr auto kCounterA = [] { return RaceSettings::Address(offsetof(RaceSettings, unk_24)); };
constexpr auto kCounterB = [] { return RaceSettings::Address(offsetof(RaceSettings, unk_28)); };
constexpr auto kCounterC = [] { return RaceSettings::Address(offsetof(RaceSettings, unk_2c)); };
constexpr auto kCounterD = [] { return RaceSettings::Address(offsetof(RaceSettings, unk_30)); };
constexpr auto kColumn = NFS_DATA_LOCATION(bss_0091CF98);

int TotalRecords() {
    return Global<int>(NFS_LOCATION_ADDRESS(kCounterD)) + Global<int>(NFS_LOCATION_ADDRESS(kCounterC)) +
           Global<int>(NFS_LOCATION_ADDRESS(kCounterB)) + Global<int>(NFS_LOCATION_ADDRESS(kCounterA));
}

}  // namespace

void RankRacersByColumn_5a4050() {
    Node head;
    head.next = &head;
    head.prev = &head;
    head.value = nullptr;

    int made = 0;
    unsigned step = 0;
    if (TotalRecords() > 0) {
        do {
            unsigned char* const record =
                Global<unsigned char*>(NFS_AT(bss_0091CF90)) + step + 0x570u;
            At<unsigned>(record, 0xa0) = 0u;

            void* const raw = ::nfs::memory::PooledListNodes::Allocate();
            if (raw != nullptr) {
                At<void*>(raw, 8) = record;
            }

            // 0x005A40D7: the links are written through the pointer whether
            // or not the allocation answered.
            Node* const node = ::nfs::Opaque(static_cast<Node*>(raw));
            Node* const tail = head.prev;
            tail->next = node;
            head.prev = node;
            node->prev = tail;
            node->next = &head;

            ++made;
            step += 0xc0u;
        } while (made < TotalRecords());
    }

    Global<int>(NFS_LOCATION_ADDRESS(kColumn)) = 1;
    for (;;) {
        int limit = Global<int>(RaceSettings::Address(offsetof(RaceSettings, lapCount)));
        if (limit >= 0xb) {
            limit = 0xb;
        }
        if (Global<int>(NFS_LOCATION_ADDRESS(kColumn)) > limit) {
            break;
        }

        ::nfs::CodeAt<SortFn>(0x00462830u)(
            &head, CodeAddress<void*>(0x0056e930u));

        int place = 1;
        for (Node* node = head.next; node != &head; node = node->next) {
            void* const value = node->value;
            At<int>(value, 0x7cu + static_cast<unsigned>(
                                       Global<int>(NFS_LOCATION_ADDRESS(kColumn))) * 4u) = place;
            if (place == 1) {
                ++At<unsigned>(value, 0xa0);
            }
            ++place;
        }

        ++Global<int>(NFS_LOCATION_ADDRESS(kColumn));
    }

    while (head.next != &head) {
        Node* const node = head.next;
        Node* const next = node->next;
        Node* const prev = node->prev;
        prev->next = next;
        next->prev = prev;
        ::nfs::memory::PooledListNodes::Release(node);
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005a4050, nfs::frontend::RankRacersByColumn_5a4050);
NFS_DIAGNOSTIC_CODE(0x005a4050, nfs::frontend::RankRacersByColumn_5a4050);
