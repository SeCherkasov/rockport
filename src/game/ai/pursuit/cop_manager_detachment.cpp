#include "game/ai/pursuit/aicopmanager.h"

#include "game/memory/legacy/memory.h"
#include "core/hook.h"

namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }

namespace nfs::ai {
namespace {
using Word = unsigned __attribute__((may_alias));
using FindInterface = void* NFS_THISCALL(void*, unsigned);
using EraseCache = void NFS_THISCALL(void*, void**, void**);
using NotifyDetached = void NFS_THISCALL(void*, void*);
using FindMembership = void**(void**, void*, void*, void* const*);
using EraseMembership = void** NFS_THISCALL(void*, void**, void*);

struct __attribute__((may_alias)) MembershipNode {
    MembershipNode* volatile next;
    MembershipNode* volatile previous;
    void* volatile value;
};
static_assert(offsetof(MembershipNode, previous) == 4);
static_assert(offsetof(MembershipNode, value) == 8);
static_assert(sizeof(MembershipNode) == 12);

struct WatcherTable { void* unk_00[3]; NotifyDetached* notifyDetached; };
struct __attribute__((may_alias)) AttachmentOwner {
    WatcherTable* table;
    void* volatile registry;
};
static_assert(offsetof(WatcherTable, notifyDetached) == 0x0c);
static_assert(offsetof(AttachmentOwner, registry) == 4);

void* LookupLeavingInterface(void* leaving, unsigned entry) {
    void* const registry = static_cast<AttachmentOwner*>(leaving)->registry;
    return Named<FindInterface>(&stl::SortedFindValue8)(registry, CodeAddress(entry));
}
MembershipNode* Node(void* value) { return static_cast<MembershipNode*>(value); }
}  // namespace

void AICopManager::DetachCachedVehicle(void* face) {
    auto* const fields = static_cast<volatile AICopManager*>(this);
    // Native captures count, search cursor and bound base separately. Address
    // arithmetic stays a wrapping DWORD even for an empty/null cache.
    const unsigned count = fields->cachedVehicleCount;
    unsigned cursor = reinterpret_cast<unsigned>(fields->cachedVehicles);
    const unsigned base = reinterpret_cast<unsigned>(fields->cachedVehicles);
    const unsigned end = base + count * 4u;
    while (cursor != end && *reinterpret_cast<void* volatile*>(cursor) != face)
        cursor += 4u;
    const unsigned currentBase = reinterpret_cast<unsigned>(fields->cachedVehicles);
    const unsigned currentCount = fields->cachedVehicleCount;
    if (cursor != currentBase + currentCount * 4u)
        CodeAt<EraseCache>(0x0041b7b0u)(&cacheTable,
            reinterpret_cast<void**>(cursor), reinterpret_cast<void**>(cursor + 4u));

    void* const watcher = fields->field_140;
    if (watcher != nullptr) {
        const auto* const table = static_cast<AttachmentOwner*>(watcher)->table;
        table->notifyDetached(watcher, face);
    }
}

void AICopManager::DetachPursuitMembership(void* unit) {
    auto* const fields = static_cast<volatile AICopManager*>(this);
    MembershipNode* const head = Node(fields->pursuits.head);
    MembershipNode* cursor = head->next;
    while (cursor != head && cursor->value != unit) cursor = cursor->next;
    if (cursor != Node(fields->pursuits.head)) {
        MembershipNode* const before = cursor->previous;
        MembershipNode* const next = cursor->next;
        before->next = next;
        // The first publication can alias a link in this same node.
        MembershipNode* const freshNext = cursor->next;
        MembershipNode* const freshBefore = cursor->previous;
        freshNext->previous = freshBefore;
        memory::PoolFree(cursor, 0x0cu, nullptr);
        auto& count = *reinterpret_cast<volatile Word*>(&fields->pursuits.count);
        count = count - 1u;
    }
}

void AICopManager::DetachRoadblockMembership(void* volatile& wanted,
                                            void* volatile& searchResult) {
    auto* const fields = static_cast<volatile AICopManager*>(this);
    MembershipNode* const head = Node(fields->roadblocks.head);
    MembershipNode* const first = head->next;
    void** const found = CodeAt<FindMembership>(0x00425460u)(
        const_cast<void**>(&searchResult), first, head, const_cast<void* const*>(&wanted));
    void* const node = *found;
    CodeAt<EraseMembership>(0x0042cb60u)(
        &roadblocks, const_cast<void**>(&wanted), node);
}

void AICopManager::ForgetDetachedWatcher(void* leaving) {
    auto* const fields = static_cast<volatile AICopManager*>(this);
    void* const watcher = fields->field_140;
    if (watcher != nullptr) {
        void* watcherRegistry = static_cast<AttachmentOwner*>(watcher)->registry;
        asm volatile("" : "+r"(watcherRegistry) : : "memory");
        void* const leavingRegistry = static_cast<AttachmentOwner*>(leaving)->registry;
        if (leavingRegistry == watcherRegistry) fields->field_140 = nullptr;
    }
}

void AICopManager::OnDetachedArgument(void* volatile& original,
                                     void* volatile& searchResult) {
    void* const leaving = original;
    void* const face = LookupLeavingInterface(leaving, 0x004040e0u);
    if (face != nullptr) {
        DetachCachedVehicle(face);
    } else {
        void* const pursuit = LookupLeavingInterface(leaving, 0x004038c0u);
        if (pursuit != nullptr) {
            DetachPursuitMembership(pursuit);
        } else {
            void* const roadblock = LookupLeavingInterface(leaving, 0x004038d0u);
            original = roadblock;
            if (roadblock != nullptr) DetachRoadblockMembership(original, searchResult);
        }
    }
    ForgetDetachedWatcher(leaving);
}

__attribute__((force_align_arg_pointer, noipa))
void AICopManager::RunDetached(AICopManager* owner, void* volatile& original,
                               void* volatile& searchResult) {
    owner->OnDetachedArgument(original, searchResult);
}

__attribute__((naked, noipa))
void NFS_THISCALL AICopManager::OnDetachedEntry(void*, void*) {
    // Borrow original S4 and native's one PUSH-ECX result cell. The search
    // writes S-4; Erase writes S4; the final POP consumes the current S-4.
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov %%esp,%%edx\n\tsub $0x38,%%ecx\n\tpush %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[run]\n\tadd $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "pop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\tret $4"
        : : [run] "i"(&AICopManager::RunDetached));
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x0042e570, nfs::ai::AICopManager::OnDetachedEntry);
NFS_DIAGNOSTIC_CODE(0x0042e570, nfs::ai::AICopManager::OnDetachedEntry);
