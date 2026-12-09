#include "game/sim/registered_interface.h"
// WRoadNav::FetchAvoidables, 0x00775A20 of zWorld2.obj. Its only caller is
// 0x00775BE0 (WRoadNav::HolePunchAvoidables).
//
// The name is the reference map's; ours said nothing about the body
// (sub_00775A20).
//
// Convention: `this` in ecx (`mov eax,[ecx+0x84]` at 0x00775A20, before the
// frame is even made) and `ret 0x8` at 0x00775A3F and 0x00775BC6 -- thiscall
// over two stack words. The first is where the answers go, the second is how
// many fit; the answer in eax is how many were written.
//
// It walks the list the nav object hands out through slot 0x6C and keeps the
// records that pass three filters:
//
//   * the record has to have a body at +0x14, and that body has to carry the
//     component keyed by 0x004039D0;
//   * when the nav's own component keyed by 0x004040D0 exists, a body that
//     matches it at +0x4 and answers yes to its slot 0x10 is dropped;
//   * when the nav is known to be driven (the component keyed by 0x004038E0
//     answering yes to slot 0x34) and the driver at slot 0xA0 exists, a body
//     whose own driver is that same driver is dropped -- unless it is the one
//     the driver is already pointed at, which is what the compare at
//     0x00401F50 asks, or unless it answers yes to slot 0x34 of whatever
//     0x0040E100 fetches out of it.
//
// The nav object is the sub-object at +0x4C of what +0x84 holds, reached the
// way the original reaches it: a null +0x84 answers nought rather than
// offsetting from nought. The second comparison against nought that follows
// (0x00775A34) can only be false and is dead, but it is the original's own
// null-check idiom and the shape is kept.
//
// The block at 0x00775BC9 is dead as well: it asks whether the record the
// body came from is null, and the walk has already refused a null one at
// 0x00775B02. It is what is left of an inlined comparison of two component
// pointers, and nothing reaches it.
//
// The walk re-reads the list head out of the returned object every turn, and
// the count is checked before the body of every turn rather than after, so a
// full array stops the walk with the current record untouched.

#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl



namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

void* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

void* const* VtableOf(void* object) {
    return *reinterpret_cast<void* const* const*>(object);
}

// Slots 0x04, 0x08, 0x6C and 0xA0 answer a pointer; slots 0x10 and 0x34
// answer a byte. All are thiscall with no stack argument.
using GetFn = void* NFS_THISCALL(void* self);
using AskFn = unsigned char NFS_THISCALL(void* self);

inline void* Get(void* object, unsigned slot) {
    return reinterpret_cast<GetFn*>(VtableOf(object)[slot / 4])(object);
}

inline unsigned char Ask(void* object, unsigned slot) {
    return reinterpret_cast<AskFn*>(VtableOf(object)[slot / 4])(object);
}

// 0x005D59F0, ours (stl/sortedmap.cpp, SortedFindValue8). Thiscall, one
// stack argument, `ret 0x4`. The keys are code addresses: the map is keyed
// by the routine that services the entry.
using FindValueFn = void* NFS_THISCALL(void* map, unsigned key);
// 0x0040E100 fixes the PursuitAI registry key. Thiscall, one stack
// argument, `ret 0x4`; it writes the answer through the pointer whether it
// found anything or not, which is why the slot needs no clearing here.
using FetchFn = unsigned char NFS_THISCALL(void* self, void** out);

inline void* FindComponent(void* owner, unsigned key) {
    return ::nfs::Named<FindValueFn>(&::nfs::stl::SortedFindValue8)(At<void*>(owner, 0x4u),
                                                   key);
}

}  // namespace

int NFS_THISCALL FetchAvoidables_775a20(void* self, void** out, int room) {
    void* const holder = At<void*>(self, 0x84u);
    void* const nav = holder != nullptr ? Bytes(holder, 0x4cu) : nullptr;
    if (nav == nullptr) {
        return 0;
    }

    // 0x00775A42..0x00775A9C.
    void* const driver = Get(nav, 0xa0u);
    void* const driven = FindComponent(nav, CodeAddress(0x004038e0u));
    const bool wanted = driven != nullptr && Ask(driven, 0x34u) != 0;

    void* pointed = nullptr;
    if (driver != nullptr && wanted) {
        void* const seat = Get(driver, 0x8u);
        if (seat != nullptr) {
            pointed = At<void*>(seat, 0x1cu);
        }
    }

    // 0x00775A9F..0x00775AC1.
    void* const mine = FindComponent(nav, CodeAddress(0x004040d0u));
    int written = 0;
    void* const list = Get(nav, 0x6cu);

    for (void* node = At<void*>(At<void*>(list, 0x4u), 0x0u);
         node != At<void*>(list, 0x4u); node = At<void*>(node, 0x0u)) {
        if (written >= room) {
            break;
        }

        void* const body = At<void*>(At<void*>(node, 0x8u), 0x14u);
        if (body == nullptr) {
            continue;
        }
        void* const found = FindComponent(body, CodeAddress(0x004039d0u));
        if (found == nullptr) {
            continue;
        }

        // 0x00775B08..0x00775B37.
        if (mine != nullptr) {
            void* const other = Get(mine, 0x4u);
            if (other != nullptr &&
                At<void*>(found, 0x4u) == At<void*>(other, 0x4u) &&
                Ask(mine, 0x10u) != 0) {
                continue;
            }
        }

        // 0x00775B39..0x00775B99.
        if (wanted && driver != nullptr) {
            void* const theirs = FindComponent(found, CodeAddress(0x00403700u));
            if (theirs != nullptr && Get(theirs, 0xa0u) == driver) {
                if (::nfs::sim::RegisteredInterface::SharesRegistry(pointed, theirs) != 0) {
                    continue;
                }
                void* slot;
                ::nfs::Named<FetchFn>(&::nfs::sim::RegisteredInterface::FindNative<
                    ::nfs::sim::RegisteredInterface::Kind::PursuitAI>)(theirs, &slot);
                if (slot != nullptr && Ask(slot, 0x34u) != 0) {
                    continue;
                }
            }
        }

        out[written] = found;
        ++written;
    }

    return written;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00775a20, nfs::world::FetchAvoidables_775a20);
NFS_DIAGNOSTIC_CODE(0x00775a20, nfs::world::FetchAvoidables_775a20);
