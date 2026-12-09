#include "game/attrib/vaults/gameplay_vault.h"
#include "game/race/objects/gameplay_object.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/containers/word_vector.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "core/original_data/shared/objects.h"

namespace nfs::race {
void NFS_THISCALL AdvanceToFlagged_5e1700(void* cursor);;
using AdvanceToFlagged_5e1700Fn = void NFS_THISCALL(void* cursor);;
}  // namespace nfs::race

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
bool NFS_THISCALL MatchesScopedCollection_5e2e70(void* self, void* outer, void* rule);
void* DefaultValuePtr(unsigned);
}  // namespace nfs::attrib
namespace nfs::race {
}  // namespace nfs::race



// CountMatching, zGameplay.obj.

namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x005F5B90, 143 bytes. Count the nodes of the chain that starts and ends
// at the node 0x0091DFEC names (cursor {node, mask -1}, stepped by
// 0x005E1700 when the first node's mask word at +0x18 is clear) that
// 0x005E2E70 accepts for `outer`, and push each accepted node onto the
// vector `found` when there is one (0x005F3AE0, given the cursor's node
// slot). The end of the chain is re-read on every step (0x005F5BFB).
// thiscall, `ret 0x8`.
int NFS_THISCALL CountMatching_5f5b90(void* self, void* outer, void* found) {
    struct Cursor {
        void* node;
        unsigned mask;
    };
    using StepFn = void NFS_THISCALL(Cursor* cursor);
    using MatchFn = bool NFS_THISCALL(void* self, void* outer, void* rule);

    int count = 0;
    Cursor cursor{race::GameplayObjectRegistry::HandlerHead(), 0xffffffffu};
    void* node = cursor.node;
    unsigned mask = cursor.mask;
    if (node == nullptr) {
        return count;
    }
    if (At<unsigned short>(node, 0x18) == 0u) {
        ::nfs::Named<::nfs::race::AdvanceToFlagged_5e1700Fn>(&::nfs::race::AdvanceToFlagged_5e1700)(&cursor);
        mask = cursor.mask;
        node = cursor.node;
    }
    if (node == nullptr) {
        return count;
    }
    for (;;) {
        cursor.node = node;
        if (::nfs::Named<MatchFn>(&::nfs::attrib::MatchesScopedCollection_5e2e70)(self, outer, node)) {
            if (found != nullptr) {
                const unsigned value = reinterpret_cast<unsigned>(cursor.node);
                static_cast<::nfs::stl::Vector*>(found)->PushWord(&value);
            }
            ++count;
        }
        node = At<void*>(node, 0x24);
        void* const end = race::GameplayObjectRegistry::HandlerHead();
        for (;;) {
            if (node == end) {
                return count;
            }
            if ((mask & At<unsigned short>(node, 0x18)) != 0u) {
                break;
            }
            node = At<void*>(node, 0x24);
        }
    }
}

}  // namespace nfs::attrib

namespace nfs::attrib {
// 0x00600170, 154 bytes. Counts the racers for which 0x005DC320(index,
// `which`, 0) answers exactly 1. The racer count is read afresh from the
// race record at +0x1968 on every step: its cached entry's byte +0x28, or
// else the attribute 0x0EBDC165 of the instance held at +0x08 (the 4-byte
// default area standing in), after reloading the two empty blocks at +0x0C
// and +0x10 (0x005FA780 through 0x0091E00C). thiscall, `ret 0x4`.
int NFS_THISCALL CountMatching_600170(void* self, unsigned which) {

    using DefaultFn = void*(unsigned bytes);
    using TestFn = int NFS_THISCALL(void* self, int index, unsigned which,
                                    unsigned flags);

    int count = 0;
    for (int i = 0;; ++i) {
        void* record = At<void*>(self, 0x1968u);
        int racers;
        void* cached = At<void*>(record, 0x4u);
        if (cached != nullptr) {
            racers = At<unsigned char>(cached, 0x28u);
        } else {
            ::nfs::attrib::GameplayVault* first = At<::nfs::attrib::GameplayVault*>(record, 0xcu);
            if (first != nullptr && first->image == nullptr) {
                ::nfs::attrib::GameplayManager::Current()->LoadVault(
            first);
            }
            ::nfs::attrib::GameplayVault* second = At<::nfs::attrib::GameplayVault*>(record, 0x10u);
            if (second != nullptr && second->image == nullptr) {
                ::nfs::attrib::GameplayManager::Current()->LoadVault(
            second);
            }
            void* slot = static_cast<const CollectionHandle*>(At<void*>(record, 0x8u))->ValuePointer(
                    0x0ebdc165u, 0u);
            if (slot == nullptr) {
                slot = ::nfs::Named<DefaultFn>(&::nfs::attrib::DefaultValuePtr)(4u);
            }
            racers = At<int>(slot, 0x0u);
        }
        if (i >= racers) {
            break;
        }
        if (::nfs::CodeAt<TestFn>(0x005dc320u)(self, i, which, 0u) == 1) {
            ++count;
        }
    }
    return count;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005f5b90, nfs::attrib::CountMatching_5f5b90);
NFS_DIAGNOSTIC_CODE(0x005f5b90, nfs::attrib::CountMatching_5f5b90);
NFS_BIND_CODE(0x00600170, nfs::attrib::CountMatching_600170);
NFS_DIAGNOSTIC_CODE(0x00600170, nfs::attrib::CountMatching_600170);
