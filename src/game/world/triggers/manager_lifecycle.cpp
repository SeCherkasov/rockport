#include "game/containers/ordered_tree_cursor.h"
#include "game/world/triggers/wtriggermanager.h"
#include "game/world/triggers/wtrigger.h"
#include "game/world/triggers/pending_exit.h"
#include "game/containers/ordered_tree.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
void NFS_THISCALL EraseSubtree_779ea0(void*, void*);
void* FindPairByKey_5d51f0(const void*, const void*, unsigned);
}
namespace nfs::world {
namespace {
using Word = unsigned __attribute__((may_alias));
using pending_exit::Node;
using pending_exit::Tree;

struct __attribute__((may_alias)) SubmittedTrigger {
    unsigned char unknown00[0x10];
    unsigned volatile flags;
};
static_assert(offsetof(SubmittedTrigger, flags) == 0x10);

Tree* CurrentTree(WTriggerManager* manager) {
    return static_cast<Tree*>(
        static_cast<volatile WTriggerManager*>(Opaque(manager))->pendingExits);
}
bool HasLiveVehicle(unsigned key) {
    // Submit uses words-before-count, unlike the update pass's lookup.
    const unsigned first = *reinterpret_cast<const volatile Word*>(
        NFS_AT(bss_0092FEB0, 4u));
    const unsigned count = *reinterpret_cast<const volatile Word*>(
        NFS_AT(bss_0092FEB0, 0xcu));
    void* const record = stl::FindPairByKey_5d51f0(
        reinterpret_cast<void*>(first),
        reinterpret_cast<void*>(first + count * 8u), key);
    return record != nullptr && *reinterpret_cast<void* const volatile*>(
        static_cast<unsigned char*>(record) + 4u) != nullptr;
}
void QueueExit(Tree* tree, void* trigger, unsigned key) {
    const pending_exit::Record entry{trigger, key};
    unsigned result[2];
    // Accepted Node18Stl insertion boundary, TC2/RET8, iterator+bool output.
    using Insert = void NFS_THISCALL(void*, void*, const void*);
    CodeAt<Insert>(0x00780270u)(tree, result, &entry);
}
void EraseExit(Tree* tree, void** result, Node* node) {
    using Erase = void NFS_THISCALL(void*, void**, void*);
    CodeAt<Erase>(0x00780330u)(tree, result, node);
}
}  // namespace

void WTriggerManager::ClearPendingExits() {
    Tree* const tree = CurrentTree(this);
    if (tree == nullptr) return;
    reinterpret_cast<containers::OrderedTreeStorage*>(tree)->ClearWith(
        &stl::EraseSubtree_779ea0);
}

void WTriggerManager::SubmitForFire(void* trigger, unsigned key) {
    SubmitArguments(trigger, key);
}

void WTriggerManager::SubmitArguments(void* const& triggerArgument,
                                      const unsigned& keyArgument) {
    // Both are captured across callbacks, in the native E+8 then E+4 order.
    const unsigned key = static_cast<const volatile unsigned&>(keyArgument);
    void* const trigger = static_cast<void* const volatile&>(triggerArgument);
    const auto* const submitted = static_cast<const volatile SubmittedTrigger*>(trigger);
    if ((submitted->flags & 0x800000u) != 0u) {
        if (key != 0u && HasLiveVehicle(key))
            QueueExit(CurrentTree(this), trigger, key);
        else
            WTrigger::FireEvents(static_cast<WTrigger*>(trigger), key);
    }
    if ((submitted->flags & 0x4000000u) != 0u)
        WTrigger::FireEvents(static_cast<WTrigger*>(trigger), key);
    if ((submitted->flags & 0x4800000u) == 0u)
        WTrigger::FireEvents(static_cast<WTrigger*>(trigger), key);
}

void WTriggerManager::RemoveReferences(void* trigger) {
    RemoveReferencesArgument(trigger);
}

void WTriggerManager::RemoveReferencesArgument(void*& argument) {
    Tree* tree = CurrentTree(this);
    Node* head = tree->head;
    Node* node = head->left;
    if (node == head) return;
    void* const trigger = static_cast<void* const volatile&>(argument);
    do {
        if (trigger == node->trigger) {
            // The original argument itself is the iterator, not a local copy.
            static_cast<void* volatile&>(argument) = node;
            reinterpret_cast<::nfs::containers::OrderedTreeCursor*>(&argument)->Next(
                ::nfs::containers::OrderedTreeNilByte::Byte15);
            void* erased;
            EraseExit(tree, &erased, node);
            tree = CurrentTree(this);
            node = static_cast<Node*>(static_cast<void* const volatile&>(argument));
            head = tree->head;
            if (node == head) return;
        }
        // Native deliberately advances again after a matching-node erase.
        node = node->Successor();
    } while (node != head);
}

struct TriggerLifecycleEntries {
    static void Submit(WTriggerManager* manager, void* const& trigger,
                       const unsigned& key) {
        manager->SubmitArguments(trigger, key);
    }
    static void Remove(WTriggerManager* manager, void*& trigger) {
        manager->RemoveReferencesArgument(trigger);
    }
};

void NFS_THISCALL ClearAllFireOnExit_77ce50(void* manager) {
    static_cast<WTriggerManager*>(manager)->ClearPendingExits();
}
__attribute__((naked)) void NFS_THISCALL SubmitForFire_7817b0(void*, void*, void*) {
    asm volatile("lea 8(%%esp),%%eax\n\tlea 4(%%esp),%%edx\n\t"
                 "push %%eax\n\tpush %%edx\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 12(%%esp),%%esp\n\tret $8"
                 :: "i"(&TriggerLifecycleEntries::Submit));
}
__attribute__((naked)) void NFS_THISCALL DeleteRefs_781bf0(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&TriggerLifecycleEntries::Remove));
}
}  // namespace nfs::world

NFS_BIND_CODE(0x0077ce50, nfs::world::ClearAllFireOnExit_77ce50);
NFS_DIAGNOSTIC_CODE(0x0077ce50, nfs::world::ClearAllFireOnExit_77ce50);
NFS_BIND_CODE(0x007817b0, nfs::world::SubmitForFire_7817b0);
NFS_DIAGNOSTIC_CODE(0x007817b0, nfs::world::SubmitForFire_7817b0);
NFS_BIND_CODE(0x00781bf0, nfs::world::DeleteRefs_781bf0);
NFS_DIAGNOSTIC_CODE(0x00781bf0, nfs::world::DeleteRefs_781bf0);
