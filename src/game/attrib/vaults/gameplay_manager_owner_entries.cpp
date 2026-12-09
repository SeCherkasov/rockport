#include "game/sim/cinematic_storage.h"
#include "game/containers/ordered_tree_cursor.h"
#include "game/attrib/vaults/gameplay_manager.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* map, unsigned key);
}

namespace nfs::attrib {
namespace {

// Borrow the established storage as words, without introducing a second class
// layout for the manager, its entries, or their polymorphic owners.
template <class T>
T Read(const void* base, unsigned offset) {
    T value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

void* EntryBinding(const void* node) {
    return Read<void*>(node, 0x10);
}

bool RingOwnerAgrees(void* against) {
    void* const active = *OpaqueAt<void*>(::nfs::sim::CinematicDirectorAddress());
    return against != nullptr
        ? active != nullptr && Read<void*>(active, 4) == Read<void*>(against, 4)
        : active == nullptr;
}

bool VectorOwnerDiffers(void* against) {
    void* const active = *OpaqueAt<void*>(NFS_AT(bss_0092C674));
    return against != nullptr
        ? active == nullptr || Read<void*>(active, 4) != Read<void*>(against, 4)
        : active != nullptr;
}

void EraseOwnedNode(GameplayManager& manager, void** next, void* node) {
    using Erase = void** NFS_THISCALL(void*, void**, void*);
    CodeAt<Erase>(0x005f1b10u)(&manager.tree_8c, next, node);
}

bool OwnerHasNonzeroLevel(void* owner) {
    using Level = long double NFS_THISCALL (*)(void*);
    const auto* table = Read<Level*>(owner, 0);
    // 5F325D compares the live x87 reply directly to m32 zero: no float
    // temporary between the virtual call and the unordered-aware != test.
    return table[0x60 / 4](owner) !=
        *reinterpret_cast<const float*>(NFS_AT(sharedFloatZero));
}

}  // namespace

__attribute__((force_align_arg_pointer))
int NFS_THISCALL GameplayManager::ReleaseOwnedEntryIfAllowed(
    GameplayManager* manager, void* wanted, void* against) {
    void* iterator = Read<void*>(manager->tree_8c.head, 0);
    // Unlike RemoveOwnedEntry, this loop observes a fresh sentinel after Inc.
    while (iterator != manager->tree_8c.head) {
        void* const map = Read<void*>(EntryBinding(iterator), 4);
        void* const held = stl::SortedFindValue8(map, CodeAddress(0x004040e0u));
        if (held != nullptr && held == wanted) {
            if (!RingOwnerAgrees(against)) {
                return 0;
            }
            EraseOwnedNode(*manager, &against, iterator);
            return 1;
        }
        reinterpret_cast<::nfs::containers::OrderedTreeCursor*>(&iterator)->Next(
            ::nfs::containers::OrderedTreeNilByte::Byte15);
    }

    void** const end = manager->field_84;
    for (void** cursor = manager->field_80; cursor != end; ++cursor) {
        void* const entry = *cursor;
        void* const owner = Read<void*>(entry, 0x6c);
        if (owner != wanted) {
            continue;
        }
        if (Read<void*>(entry, 0x6c) != nullptr &&
            (Read<unsigned char>(entry, 0x4d) & 1) != 0) {
            return 0;
        }
        if (!VectorOwnerDiffers(against) || !OwnerHasNonzeroLevel(owner)) {
            return 0;
        }

        // The virtual level query can change both vector boundaries.
        void** const first = manager->field_80;
        void* head = nullptr;
        if (first != nullptr) {
            void** const last = manager->field_84;
            if (static_cast<unsigned>(last - first) != 0) {
                head = *first;
            }
        }
        return entry == head ? 1 : 0;
    }
    return 1;
}

__attribute__((force_align_arg_pointer))
void NFS_THISCALL GameplayManager::RemoveOwnedEntry(GameplayManager* manager,
                                                   void* owner) {
    void* const head = manager->tree_8c.head;
    void* node = Read<void*>(head, 0);
    if (node == head) {
        return;
    }
    do {
        void* const bound = EntryBinding(node);
        const bool matches = bound == nullptr
            ? owner == nullptr
            : owner != nullptr && Read<void*>(bound, 4) == Read<void*>(owner, 4);
        if (matches) {
            void* held = owner;
            EraseOwnedNode(*manager, &held, node);
            return;
        }
        reinterpret_cast<::nfs::containers::OrderedTreeCursor*>(&node)->Next(
            ::nfs::containers::OrderedTreeNilByte::Byte15);
    } while (node != head);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005f3160, nfs::attrib::GameplayManager::ReleaseOwnedEntryIfAllowed);
NFS_DIAGNOSTIC_CODE(0x005f3160, nfs::attrib::GameplayManager::ReleaseOwnedEntryIfAllowed);
NFS_BIND_CODE(0x005f32b0, nfs::attrib::GameplayManager::RemoveOwnedEntry);
NFS_DIAGNOSTIC_CODE(0x005f32b0, nfs::attrib::GameplayManager::RemoveOwnedEntry);
