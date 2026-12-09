#pragma once

#include "game/containers/linked_list.h"
#include "game/containers/ordered_tree.h"
#include "game/lua/state/value_stack.h"

#include <cstddef>

namespace nfs::lua {

struct RuntimeBucketValue {
    unsigned key;
    void* freeHead;
};
using RuntimeBucketNode = stl::TreeNode<RuntimeBucketValue>;
using RuntimeBuckets = stl::Tree<RuntimeBucketValue>;
struct __attribute__((may_alias)) RuntimeBlockNode {
    containers::RingLinks links;
    void* block;
};

struct __attribute__((may_alias)) LuaRuntime {
    ValueStack* state;
    unsigned arenaCapacity;
    unsigned arenaUsed;
    unsigned char* arena;
    void* freeLists[16];
    RuntimeBuckets buckets;
    containers::NodeList externalBlocks;
    unsigned char* snapshot;
    unsigned snapshotPlainBytes;
    unsigned char snapshotPacked;
    unsigned char allocationPressure;
    unsigned char unk_72[2];
    int references;

    static LuaRuntime* Current();
    static void InitializeGlobal(unsigned arenaBytes);
    static void ShutdownGlobal();
    ValueStack* Interpreter() const;
    void Retain();
    unsigned ReleaseReference();
    LuaRuntime* Initialize(unsigned arenaBytes);
    void OpenInterpreter();
    void ClearExternalBlocks();
    void ReleaseResetSnapshot();
    void TakeResetSnapshot();
    unsigned RestoreResetSnapshot();
    void* Allocate(unsigned bytes);
    void Release(void* block, unsigned bytes);
    void* Reallocate(void* block, unsigned before, unsigned after);
    void Destroy();
    static LuaRuntime* Delete(LuaRuntime* runtime, unsigned flags);

private:
    struct Lifetime {
        LuaRuntime* runtime;
        volatile int stage;
        unsigned arenaBytes;
    };
    static void ConstructMembers(void* payload);
    static void DestroyMembers(void* payload);
    static void ReleaseNextMember(void* payload);
    static void UnwindMembers(void* payload);
    static void InitializeGlobalBody(void* payload);
    static void UnwindGlobal(void* payload);
    void ClearResetSnapshotMetadata() volatile;
    void ReleaseHeldResetSnapshot(void* block);
    void InvalidateResetSnapshotClients();
    unsigned RestoreResetSnapshotBytes();
    void ClearBuckets();
    void DestroyBucketStorage();
    void DestroyBlockStorage();
};
static_assert(sizeof(RuntimeBucketNode) == 0x18);
static_assert(offsetof(RuntimeBucketNode, parent) == 4);
static_assert(offsetof(RuntimeBucketNode, right) == 8);
static_assert(offsetof(RuntimeBucketNode, value) == 0xc);
static_assert(offsetof(RuntimeBucketValue, freeHead) == 4);
static_assert(offsetof(RuntimeBucketNode, is_nil) == 0x15);
static_assert(sizeof(RuntimeBuckets) == 0xc);
static_assert(offsetof(RuntimeBuckets, head) == 4);
static_assert(offsetof(RuntimeBuckets, size) == 8);
static_assert(sizeof(RuntimeBlockNode) == 0xc);
static_assert(offsetof(RuntimeBlockNode, block) == 8);
static_assert(offsetof(LuaRuntime, state) == 0);
static_assert(offsetof(LuaRuntime, arenaCapacity) == 4);
static_assert(offsetof(LuaRuntime, arenaUsed) == 8);
static_assert(offsetof(LuaRuntime, arena) == 0xc);
static_assert(offsetof(LuaRuntime, freeLists) == 0x10);
static_assert(offsetof(LuaRuntime, buckets) == 0x50);
static_assert(offsetof(LuaRuntime, externalBlocks) == 0x5c);
static_assert(offsetof(LuaRuntime, snapshot) == 0x68);
static_assert(offsetof(LuaRuntime, snapshotPlainBytes) == 0x6c);
static_assert(offsetof(LuaRuntime, snapshotPacked) == 0x70);
static_assert(offsetof(LuaRuntime, allocationPressure) == 0x71);
static_assert(offsetof(LuaRuntime, unk_72) == 0x72);
static_assert(offsetof(LuaRuntime, references) == 0x74);
static_assert(sizeof(LuaRuntime) == 0x78);

}  // namespace nfs::lua
