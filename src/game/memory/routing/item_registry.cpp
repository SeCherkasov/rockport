#include "game/memory/routing/item_registry.h"
#include "game/containers/linked_list.h"
#include "game/runtime/exit_registry.h"
#include "core/hook.h"

namespace nfs::memory {
namespace {
using Word = unsigned __attribute__((may_alias, aligned(1)));
unsigned ReadWord(unsigned address) {
    const unsigned value = *reinterpret_cast<const volatile Word*>(address);
    asm volatile("" : : : "memory");
    return value;
}
// Native exit marker is empty: the registry borrows its owners.
void FinishMemoryItemRegistry() {}

__attribute__((force_align_arg_pointer))
int InitializeMemoryItemRegistry() {
    containers::RingLinks::InitializeSentinel(&detail::memoryItemRegistrySentinel);
    return runtime::ExitRegistry::RegisterAtExit(&FinishMemoryItemRegistry);
}

unsigned OwnerOfLink(unsigned link) {
    return link != 0u ? link - offsetof(MemoryItemOwner, nextLink) : 0u;
}
}  // namespace

MemoryItemOwner* MemoryItemRegistry::FindFromLink(unsigned link, unsigned key) {
    const unsigned sentinel = reinterpret_cast<unsigned>(&detail::memoryItemRegistrySentinel) -
        static_cast<unsigned>(offsetof(MemoryItemOwner, nextLink));
    unsigned owner = OwnerOfLink(link);
    while (owner != sentinel) {
        if (ReadWord(owner + offsetof(MemoryItemOwner, key)) == key) {
            return reinterpret_cast<MemoryItemOwner*>(owner);
        }
        link = ReadWord(owner + offsetof(MemoryItemOwner, nextLink));
        owner = OwnerOfLink(link);
    }
    // A null link is a null owner, not the sentinel. The next key read is
    // still attempted, as in the original; no new null-stop policy is added.
    return nullptr;
}

unsigned MemoryItemRegistry::MatchReply(unsigned ownerKey, unsigned key) {
    if (key == ownerKey) return (key & 0xffffff00u) | 1u;
    MemoryItemOwner* const owner = Find(key);
    if (owner == nullptr) return 0u;
    return (reinterpret_cast<unsigned>(owner) & 0xffffff00u) | 1u;
}

MemoryItemOwner* MemoryItemRegistry::ResolveRecipient(MemoryItemOwner* owner,
    unsigned ownerKey, unsigned itemKey) {
    // The owner's key is captured before the item key. Neither is re-read
    // after the lookup, and a matching owner bypasses the global registry.
    return itemKey == ownerKey ? owner : Find(itemKey);
}
}  // namespace nfs::memory

NFS_BIND_CODE(0x00884bc0, nfs::memory::InitializeMemoryItemRegistry);
NFS_DIAGNOSTIC_CODE(0x00884bc0, nfs::memory::InitializeMemoryItemRegistry);
