#include "game/containers/ordered_tree_sentinels.h"
#include "game/memory/runtime_memory.h"
#include "game/lua/runtime/interpreter_memory_callbacks.h"
#include "game/lua/runtime/lua_runtime.h"
#include "game/lua/runtime/lua_runtime_publication.h"

#include "core/fill.h"
#include "core/original.h"
#include "game/memory/heap/general_heap.h"
#include "platform/runtime_cleanup.h"
#include "game/lua/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::lua {
LuaRuntime* LuaRuntime::Current() {
    return CurrentLuaRuntimeStorage();
}

void LuaRuntime::ConstructMembers(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    LuaRuntime* const runtime = lifetime.runtime;
    auto& storage = *static_cast<volatile LuaRuntime*>(runtime);
    storage.state = nullptr;
    storage.arenaCapacity = 0;
    storage.arenaUsed = 0;
    storage.arena = nullptr;
    storage.buckets.head = static_cast<RuntimeBucketNode*>(::nfs::containers::AllocateSentinel_60cac0());
    static_cast<volatile RuntimeBucketNode*>(storage.buckets.head)->is_nil = 1;
    RuntimeBucketNode* head = storage.buckets.head;
    static_cast<volatile RuntimeBucketNode*>(head)->parent = head;
    head = storage.buckets.head;
    static_cast<volatile RuntimeBucketNode*>(head)->left = head;
    head = storage.buckets.head;
    static_cast<volatile RuntimeBucketNode*>(head)->right = head;
    storage.buckets.size = 0;
    lifetime.stage = 0;
    runtime->externalBlocks.Initialize(0xcu);
    lifetime.stage = 1;
    storage.snapshot = nullptr;
    storage.snapshotPlainBytes = 0;
    storage.snapshotPacked = 0;
    storage.allocationPressure = 0;
    storage.references = 0;
    storage.arenaCapacity = lifetime.arenaBytes;
    void* const arena = memory::GeneralHeap::Allocate(lifetime.arenaBytes, 0);
    const unsigned bytes = storage.arenaCapacity;
    storage.arena = static_cast<unsigned char*>(arena);
    FillBlock(arena, 0, bytes);
    FillWords(runtime->freeLists, 0, 16);
    InterpreterMemoryCallbacks::InstallRuntimeDefaults();
    lifetime.stage = -1;
}

LuaRuntime* LuaRuntime::Initialize(unsigned arenaBytes) {
    Lifetime lifetime{this, -1, arenaBytes};
    platform::RunWithRuntimeCleanup(ConstructMembers, UnwindMembers, &lifetime);
    return this;
}

void LuaRuntime::InitializeGlobalBody(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    // The typed allocator is the same provider used by the native new relay.
    lifetime.runtime = static_cast<LuaRuntime*>(memory::runtime::Allocate(sizeof(LuaRuntime)));
    lifetime.stage = 0;
    LuaRuntime* runtime = lifetime.runtime;
    if (runtime != nullptr) runtime = runtime->Initialize(lifetime.arenaBytes);
    CurrentLuaRuntimeStorage() = runtime;
    runtime->OpenInterpreter();
    lifetime.stage = -1;
}

void LuaRuntime::UnwindGlobal(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    if (lifetime.stage == 0) {
        lifetime.stage = -1;
        // Native keeps this allocation protected through Open; no dtor here.
        ::nfs::memory::runtime::Release(lifetime.runtime);
    }
}

void LuaRuntime::InitializeGlobal(unsigned arenaBytes) {
    Lifetime lifetime{nullptr, -1, arenaBytes};
    platform::RunWithRuntimeCleanup(InitializeGlobalBody, UnwindGlobal, &lifetime);
}
}  // namespace nfs::lua
