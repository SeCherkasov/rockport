#include "game/lua/memory/closure.h"
#include "game/lua/strings/interned_string.h"
#include "game/lua/runtime/lua_runtime_buckets.h"
#include "game/lua/runtime/lua_runtime_publication.h"
#include "game/lua/bindings/script_event_procedures.h"
#include "game/lua/debug/stack_diagnostics.h"
#include "game/lua/state/thread_lifecycle.h"
#include "game/lua/state/state_creation.h"
#include "game/lua/tables/table_access.h"

#include "core/fill.h"
#include "core/original.h"
#include "game/memory/heap/general_heap.h"
#include "game/memory/pools/fast_memory.h"
#include "game/memory/release_transport.h"
#include "platform/runtime_cleanup.h"
#include "game/lua/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::lua {
namespace {
struct __attribute__((may_alias)) RuntimeShared {
    unsigned char unk_00[0x20];
    unsigned collectionThreshold;
    unsigned unk_24;
    unsigned panic;
    Value unk_2c;
    Value defaultMetatable;
};
struct __attribute__((may_alias)) RuntimeNativeClosurePrefix {
    unsigned char unk_00[0xc];
    unsigned function;
};
struct __attribute__((may_alias)) TableHeader {
    unsigned char unk_00[8];
    unsigned metatable;
};
static_assert(offsetof(RuntimeShared, panic) == 0x28);
static_assert(offsetof(RuntimeShared, defaultMetatable) == 0x34);
static_assert(offsetof(RuntimeNativeClosurePrefix, function) == 0xc);
static_assert(offsetof(TableHeader, metatable) == 8);
Value* Offset(Value* value, unsigned bytes) {
    return reinterpret_cast<Value*>(reinterpret_cast<unsigned>(value) + bytes);
}
volatile RuntimeShared* Shared(ValueStack* state) {
    return reinterpret_cast<volatile RuntimeShared*>(
        static_cast<volatile ValueStack*>(state)->shared);
}
volatile RuntimeBlockNode* BlockNode(containers::RingLinks* links) {
    return reinterpret_cast<volatile RuntimeBlockNode*>(links);
}
}

void LuaRuntime::OpenInterpreter() {
    auto& storage = *static_cast<volatile LuaRuntime*>(this);
    ValueStack* current = StateCreation::Create();
    storage.state = current;
    Shared(current)->panic = reinterpret_cast<unsigned>(&StackDiagnostics::DescribeAndReturnNull);
    TableStorage::PushEmpty(storage.state);
    current = storage.state;
    auto* stack = static_cast<volatile ValueStack*>(current);
    auto* top = static_cast<volatile Value*>(stack->top);
    top->kind = 4;
    top->payload = reinterpret_cast<unsigned>(InternedString::Intern(
        current, reinterpret_cast<const char*>(NFS_AT(rdata_008A4454)), 7));
    stack->top = Offset(stack->top, 8);
    current = storage.state;
    auto* const closure = reinterpret_cast<volatile RuntimeNativeClosurePrefix*>(NativeClosure::Create(current, 0));
    closure->function = reinterpret_cast<unsigned>(&ScriptEventProcedures::BindTopName);
    stack = static_cast<volatile ValueStack*>(current);
    top = static_cast<volatile Value*>(stack->top);
    top->payload = reinterpret_cast<unsigned>(closure);
    top->kind = 6;
    stack->top = Offset(stack->top, 8);
    current = storage.state;
    stack = static_cast<volatile ValueStack*>(current);
    Value* const tableTop = stack->top;
    TableAccess::SetEntry(current, Offset(tableTop, 0u - 0x18),
        Offset(tableTop, 0u - 0x10), Offset(tableTop, 0u - 8));
    stack->top = Offset(stack->top, 0u - 0x10);
    current = storage.state;
    stack = static_cast<volatile ValueStack*>(current);
    auto* slot = static_cast<volatile Value*>(Offset(stack->top, 0u - 8));
    if (slot->kind == 0) slot = &Shared(current)->defaultMetatable;
    const unsigned kind = stack->globals.kind;
    if (kind == 5 || kind == 7) {
        const unsigned metatable = slot->payload;
        reinterpret_cast<volatile TableHeader*>(stack->globals.payload)->metatable = metatable;
    }
    stack->top = Offset(stack->top, 0u - 8);
    Shared(storage.state)->collectionThreshold = 0x40000000;
}

void LuaRuntime::ClearExternalBlocks() {
    auto& blocks = static_cast<volatile LuaRuntime*>(this)->externalBlocks;
    containers::RingLinks* head = blocks.head;
    auto* node = static_cast<containers::RingLinks*>(BlockNode(head)->links.next);
    while (node != head) {
        memory::GeneralHeap::Free(BlockNode(node)->block);
        node = static_cast<containers::RingLinks*>(BlockNode(node)->links.next);
        head = blocks.head;
    }
    head = blocks.head;
    node = static_cast<containers::RingLinks*>(BlockNode(head)->links.next);
    BlockNode(head)->links.next = head;
    head = blocks.head;
    BlockNode(head)->links.previous = head;
    head = blocks.head;
    blocks.size = 0;
    while (node != head) {
        auto* const next = static_cast<containers::RingLinks*>(BlockNode(node)->links.next);
        memory::FastMem::Global().Free(node, sizeof(RuntimeBlockNode), nullptr);
        head = blocks.head;
        node = next;
    }
}

void LuaRuntime::ClearBuckets() {
    auto& tree = static_cast<volatile LuaRuntime*>(this)->buckets;
    auto* head = static_cast<volatile RuntimeBucketNode*>(tree.head);
    // 0x0060C630: release the right subtree before following the left link.
    RuntimeBuckets::ReleaseSubtree<RuntimeBucketTraits>(head->parent);
    head = tree.head;
    head->parent = const_cast<RuntimeBucketNode*>(head);
    head = tree.head;
    tree.size = 0;
    head->left = const_cast<RuntimeBucketNode*>(head);
    head = tree.head;
    head->right = const_cast<RuntimeBucketNode*>(head);
}

void LuaRuntime::DestroyBlockStorage() {
    externalBlocks.ClearDetached(sizeof(RuntimeBlockNode));
    auto& blocks = static_cast<volatile LuaRuntime*>(this)->externalBlocks;
    if (void* const head = blocks.head) memory::FastMem::Global().Free(head, sizeof(RuntimeBlockNode), nullptr);
    blocks.head = nullptr;
}

void LuaRuntime::DestroyBucketStorage() {
    auto& tree = static_cast<volatile LuaRuntime*>(this)->buckets;
    RuntimeBucketNode* const head = tree.head;
    RuntimeBucketNode* const first = static_cast<volatile RuntimeBucketNode*>(head)->left;
    // 0x00619EF0: erase the range before releasing the current sentinel.
    RuntimeBucketNode* out;
    buckets.EraseRange<RuntimeBucketTraits>(&out, first, head);
    if (void* const sentinel = tree.head) memory::FastMem::Global().Free(sentinel, sizeof(RuntimeBucketNode), nullptr);
    tree.head = nullptr;
    tree.size = 0;
}

void LuaRuntime::ReleaseNextMember(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    const int stage = lifetime.stage;
    lifetime.stage = stage - 1;
    if (stage == 1) lifetime.runtime->DestroyBlockStorage();
    else lifetime.runtime->DestroyBucketStorage();
}
void LuaRuntime::UnwindMembers(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    if (lifetime.stage >= 0) {
        platform::RunWithRuntimeCleanup(ReleaseNextMember, UnwindMembers, payload);
        UnwindMembers(payload);
    }
}

void LuaRuntime::DestroyMembers(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    LuaRuntime* const runtime = lifetime.runtime;
    auto& storage = *static_cast<volatile LuaRuntime*>(runtime);
    ValueStack* const state = storage.state;
    lifetime.stage = 1;
    if (state != nullptr) ThreadLifecycle::Close(state);
    if (void* const arena = storage.arena) memory::GeneralHeap::Free(arena);
    void* const snapshot = storage.snapshot;
    storage.arena = nullptr;
    storage.arenaCapacity = 0;
    runtime->ReleaseHeldResetSnapshot(snapshot);
    runtime->ClearExternalBlocks();
    runtime->ClearBuckets();
    lifetime.stage = 0;
    runtime->DestroyBlockStorage();
    lifetime.stage = -1;
    runtime->DestroyBucketStorage();
}
void LuaRuntime::Destroy() {
    Lifetime lifetime{this, -1, 0};
    platform::RunWithRuntimeCleanup(DestroyMembers, UnwindMembers, &lifetime);
}
LuaRuntime* LuaRuntime::Delete(LuaRuntime* runtime, unsigned flags) {
    runtime->Destroy();
    if ((flags & 1u) != 0) memory::runtime::ReleaseUnspecified(runtime);
    return runtime;
}
void LuaRuntime::ShutdownGlobal() {
    LuaRuntime* const runtime = Current();
    if (runtime != nullptr) {
        runtime->Destroy();
        memory::runtime::ReleaseUnspecified(runtime);
    }
    CurrentLuaRuntimeStorage() = nullptr;
}

ValueStack* LuaRuntime::Interpreter() const {
    return static_cast<const volatile LuaRuntime*>(this)->state;
}

void LuaRuntime::Retain() {
    auto& storage = *static_cast<volatile LuaRuntime*>(this);
    storage.references = __builtin_bit_cast(int,
        static_cast<unsigned>(storage.references) + 1u);
}

}  // namespace nfs::lua
