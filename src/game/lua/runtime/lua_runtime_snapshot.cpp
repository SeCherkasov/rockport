#include "game/lua/runtime/lua_runtime.h"

#include "core/fill.h"
#include "game/file/archives/block_compression.h"
#include "game/file/archives/block_decompression.h"
#include "game/memory/heap/general_heap.h"
#include "game/race/handlers/gameplay_handler.h"
#include "game/race/objects/gameplay_object_cursor.h"

namespace nfs::file {
void NFS_THISCALL PublishNamedRecord_5f6ba0(void* self, int finish);
}

namespace nfs::lua {
namespace {

struct SnapshotScratch {
    unsigned char* output;
    unsigned char* heapBlock;
};

SnapshotScratch FindSnapshotScratch(const volatile LuaRuntime& runtime,
                                    unsigned tailRoom) {
    const unsigned largest = memory::GeneralHeap::LargestFreeBlock(0);
    // 609F52/6502F0: take a fresh used size after the heap query; LEA wraps.
    const unsigned used = runtime.arenaUsed;
    const unsigned required = used * 2u + 18u;
    if (required <= tailRoom) {
        const auto arena = reinterpret_cast<unsigned>(runtime.arena);
        const unsigned liveUsed = runtime.arenaUsed;
        return {reinterpret_cast<unsigned char*>(arena + liveUsed), nullptr};
    }
    if (required <= largest) {
        auto* const block = static_cast<unsigned char*>(
            memory::GeneralHeap::Allocate(required, memory::kHeapFromBottom));
        return {block, block};
    }
    return {nullptr, nullptr};
}

}  // namespace

void LuaRuntime::ClearResetSnapshotMetadata() volatile {
    snapshot = nullptr;
    snapshotPlainBytes = 0;
    snapshotPacked = 0;
}

void LuaRuntime::ReleaseHeldResetSnapshot(void* block) {
    if (block != nullptr) memory::GeneralHeap::Free(block);
    // A free callback can alter the runtime. The clears still belong to this
    // runtime and follow the call even when the originally held block was null.
    ClearResetSnapshotMetadata();
}

void LuaRuntime::ReleaseResetSnapshot() {
    ReleaseHeldResetSnapshot(static_cast<volatile LuaRuntime*>(this)->snapshot);
}

void LuaRuntime::TakeResetSnapshot() {
    auto& runtime = *static_cast<volatile LuaRuntime*>(this);
    if (void* const old = runtime.snapshot) memory::GeneralHeap::Free(old);
    const unsigned used = runtime.arenaUsed;
    const unsigned capacity = runtime.arenaCapacity;
    runtime.ClearResetSnapshotMetadata();
    const SnapshotScratch scratch = FindSnapshotScratch(runtime, capacity - used);

    const unsigned char* source = runtime.arena;
    unsigned bytes = runtime.arenaUsed;
    if (scratch.output != nullptr) {
        runtime.snapshotPacked = 1;
        bytes = file::BlockCompressor::Encode(source, bytes, scratch.output);
        source = scratch.output;
    } else {
        runtime.snapshotPacked = 0;
    }

    // Publish the fresh plain size before allocation, then the allocation
    // before the forward copy. Only heap scratch has a final release.
    runtime.snapshotPlainBytes = runtime.arenaUsed;
    auto* const copy = static_cast<unsigned char*>(memory::GeneralHeap::Allocate(bytes, 0));
    runtime.snapshot = copy;
    CopyBlock(copy, source, bytes);
    if (scratch.heapBlock != nullptr) memory::GeneralHeap::Free(scratch.heapBlock);
}

void LuaRuntime::InvalidateResetSnapshotClients() {
    race::GameplayObjectCursor activities;
    race::GameplayObjectCursor handlers;
    activities.BeginActivities(0xffffffffu);
    while (race::GameplayObject* const activity = activities.CurrentActivity()) {
        file::PublishNamedRecord_5f6ba0(activity, 1);
        activities.NextActivity();
    }
    handlers.BeginHandlers(0xffffffffu);
    while (race::GameplayHandler* const handler = handlers.CurrentHandler()) {
        handler->InvalidateScript();
        handlers.NextHandler();
    }
}

unsigned LuaRuntime::RestoreResetSnapshotBytes() {
    auto& runtime = *static_cast<volatile LuaRuntime*>(this);
    if (runtime.snapshotPacked != 0) {
        unsigned char* const arena = runtime.arena;
        const void* const snapshot = runtime.snapshot;
        (void)file::BlockDecompressor::Decode(snapshot, arena);
    } else {
        const unsigned bytes = runtime.snapshotPlainBytes;
        const void* const snapshot = runtime.snapshot;
        void* const arena = runtime.arena;
        CopyBlock(arena, snapshot, bytes);
    }
    const unsigned restored = runtime.snapshotPlainBytes;
    runtime.arenaUsed = restored;
    runtime.allocationPressure = 0;
    return restored;
}

unsigned LuaRuntime::RestoreResetSnapshot() {
    const int references = static_cast<volatile LuaRuntime*>(this)->references;
    if (references > 0) return static_cast<unsigned>(references);
    InvalidateResetSnapshotClients();
    ClearExternalBlocks();
    FillWords(freeLists, 0, 16);
    ClearBuckets();
    return RestoreResetSnapshotBytes();
}

unsigned LuaRuntime::ReleaseReference() {
    auto& runtime = *static_cast<volatile LuaRuntime*>(this);
    const unsigned left = static_cast<unsigned>(runtime.references) - 1u;
    const unsigned char pressure = runtime.allocationPressure;
    const int remaining = __builtin_bit_cast(int, left);
    runtime.references = remaining;
    if (pressure != 0 && remaining < 1) return RestoreResetSnapshot();
    return left;
}

}  // namespace nfs::lua
