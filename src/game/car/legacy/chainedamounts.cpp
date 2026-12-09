#include "game/car/vehicles/physics_vehicle_registry.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// SumChainedAmounts, zPhysics.obj.

// 0x00683C80, the only body here. Its one caller is 0x00687710, and that one
// walks the same chain the same way, which is where the shape of the record
// below was read from.
//
// Walk registered vehicles and sum their recorded amounts. A scratch list
// records keys already counted.
//
// This intrusive list contains the PVehicle hook at +0xC8. The original
// 0x00683CDA subtracts that offset from the sentinel for comparison; this
// traversal compares hooks directly and recovers only actual vehicles.
//
//
// The key is an index into the arena at 0x009B09D8, records of 0xD0 bytes;
// the field at +0x94 of the indexed record decides whether a repeat is
// skipped. Two values, 1 and 2, suppress the second and later sightings of a
// key. Every other value files the record again, duplicate key and all, and
// adds its amount a second time -- that is not a slip in the reading: the two
// compares at 0x00683D2E and 0x00683D33 are the only guard on the path, and
// everything that fails them falls into the insert at 0x00683D38.
//
// The list itself is MSVC's std::list of a three-word value: the sentinel from
// 0x00674BD0, nodes of 0x14 bytes from _Buynode at 0x00675720, and the size
// bumped through _Incsize at 0x00681BD0. All three are ours, so they go by
// name. The value copied into each node is three words off the record and not
// one -- the original hands _Buynode the address of the key and it copies the
// key, the amount and the word after them -- and only the first of the three
// is ever read back.
//
// The exception frame is not reproduced. The module is built without
// unwinding and MSVC's frame has nothing to attach to here: the handler at
// 0x0087B6F8 covers the list, and the only thing it would do is free the nodes
// on a throw out of the pool, which cannot throw.

namespace nfs::stl {
void NFS_THISCALL ListIncsize(void* self, unsigned count);
}  // namespace nfs::stl


namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Record fields, all read off 0x00683C80 and confirmed against the same walk
// inlined in the caller at 0x00687770..0x00687790.
constexpr unsigned kKeyAt = 0x18cu;      // index into the arena below
constexpr unsigned kAmountAt = 0x190u;   // what the answer accumulates

constexpr auto kArena = NFS_DATA_LOCATION(bss_009B09D8);
constexpr unsigned kArenaStride = 0xd0u;
constexpr unsigned kArenaKindAt = 0x94u;

// A node is two links and three words; the pool block is 0x14 bytes and both
// _Buynode and the frees at the tail pass that size.
constexpr unsigned kNodeSize = 0x14u;

struct Node {
    Node* next;          // +0x00
    Node* prev;          // +0x04
    unsigned value[3];   // +0x08
};

// std::list's head as MSVC 7.1 laid it out: the allocator, which nothing
// reads, then the sentinel node and the size.
struct List {
    void* allocator;     // +0x00
    Node* head;          // +0x04
    unsigned size;       // +0x08
};

}  // namespace

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using ListIncsizeFn = decltype(::nfs::stl::ListIncsize);

unsigned SumChainedAmounts_683c80() {
    unsigned total = 0;

    List list;
    list.head = static_cast<Node*>(::nfs::containers::NodeList::CreateSentinel(0x14u));
    list.size = 0;

    auto* const head = &PhysicsVehicleRegistry();
    void* link = head->next;
    while (link != head) {
        auto* const record = PhysicsVehicleFromRegistryLink(link);
        const unsigned key = At<unsigned>(record, kKeyAt);

        // Has the key been filed already? The scan starts at the first node
        // every time and stops on the sentinel.
        bool seen = false;
        Node* scan = list.head->next;
        if (scan != list.head) {
            for (;;) {
                if (scan->value[0] == key) {
                    seen = true;
                    break;
                }
                scan = scan->next;
                if (scan == list.head) {
                    break;
                }
            }
        }

        bool file = true;
        if (seen) {
            const unsigned kind = At<unsigned>(
                Global<unsigned char*>(NFS_LOCATION_ADDRESS(kArena)) + key * kArenaStride,
                kArenaKindAt);
            file = (kind != 1u && kind != 2u);
        }

        unsigned added = 0;
        if (file) {
            // push_back, spelled the way the original spells it: the new node
            // is built with the old last as its predecessor, the size is
            // raised, and then the two links either side of it are closed.
            Node* const previousLast = list.head->prev;
            Node* const node = static_cast<Node*>(::nfs::containers::NodeList::CreateWordNode(
                3u, list.head, previousLast, &At<unsigned>(record, kKeyAt)));
            ::nfs::Named<ListIncsizeFn>(&::nfs::stl::ListIncsize)(&list, 1u);
            list.head->prev = node;
            node->prev->next = node;

            added = At<unsigned>(record, kAmountAt);
        }

        total += added;

        link = record->physicsRegistryLink.next;
    }

    // ~list. The head is emptied before the walk, exactly as the original
    // does it, and the sentinel is freed last.
    Node* node = list.head->next;
    list.head->next = list.head;
    list.head->prev = list.head;
    if (node != list.head) {
        for (;;) {
            Node* const next = node->next;
            memory::PoolFree(node, kNodeSize, nullptr);
            if (next == list.head) {
                break;
            }
            node = next;
        }
    }
    memory::PoolFree(list.head, kNodeSize, nullptr);

    return total;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00683c80, nfs::car::SumChainedAmounts_683c80);
NFS_DIAGNOSTIC_CODE(0x00683c80, nfs::car::SumChainedAmounts_683c80);
