#include "game/lua/input/chunk_execution.h"
#include "game/lua/runtime/lua_runtime.h"
#include "game/lua/state/value_stack.h"
#include "game/race/handlers/gameplay_handler.h"

#include "core/original.h"
#include "game/file/archives/block_decompression.h"
#include "game/file/archives/packed_block.h"
#include "game/memory/runtime_memory.h"
#include "game/race/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::race {
namespace {
// These are observed prefixes, not the full attribute allocation sizes.
struct __attribute__((may_alias)) HandlerDefinition {
    const char* name;
    unsigned messageKind;
};
struct __attribute__((may_alias)) ScriptBlob {
    unsigned bytes;
    void* data;
};
struct __attribute__((may_alias)) CompressedHeader {
    unsigned unk_00;
    unsigned unk_04;
    unsigned bytes;
};
static_assert(offsetof(HandlerDefinition, messageKind) == 4);
static_assert(offsetof(ScriptBlob, data) == 4);
static_assert(offsetof(CompressedHeader, bytes) == 8);
}

GameplayHandler* GameplayHandler::Initialize(const unsigned* description) {
    object.Initialize(description, static_cast<unsigned>(kKind));
    auto& storage = *static_cast<volatile GameplayHandler*>(this);
    storage.object.vtable = NFS_AT(gameplayObjectInterfaceTables,
        __builtin_offsetof(::nfs::copy::GameplayObjectInterfaceTables, handler));
    storage.scriptPrepared = 0;
    return this;
}

const char* GameplayHandler::Name() const {
    const unsigned base = static_cast<const volatile GameplayObject*>(&object)->attributes.base;
    return reinterpret_cast<const volatile HandlerDefinition*>(base)->name;
}

unsigned GameplayHandler::MessageKind() const {
    const unsigned base = static_cast<const volatile GameplayObject*>(&object)->attributes.base;
    return reinterpret_cast<const volatile HandlerDefinition*>(base)->messageKind;
}

void GameplayHandler::PrepareScript(void* state) {
    unsigned char scratch[0x1000];
    // Native reserves the whole frame before checking scriptPrepared.
    __asm__ __volatile__("" : : "r"(scratch) : "memory");
    auto& storage = *static_cast<volatile GameplayHandler*>(this);
    if (storage.scriptPrepared != 0) {
        return;
    }
    const auto* const blob = static_cast<const volatile ScriptBlob*>(
        object.attributes.ValuePointer(0x9a4a020au, 0));
    if (blob == nullptr) {
        return;
    }
    void* const data = blob->data;
    const unsigned bytes = blob->bytes;
    if (bytes == 0) {
        return;
    }
    int status;
    const char* const chunkName = reinterpret_cast<const char*>(NFS_AT(rdata_008A3934));
    if (file::PackedBlock::IsRecognized(data) != 0) {
        const auto* const header = static_cast<const volatile CompressedHeader*>(data);
        const unsigned unpacked = header->bytes;
        void* heap = nullptr;
        void* output = scratch;
        if (unpacked > sizeof(scratch)) {
            heap = memory::runtime::Allocate(unpacked);
            output = heap;
        }
        (void)file::BlockDecompressor::Decode(data, output);
        const unsigned decodedBytes = header->bytes;
        status = lua::ChunkExecution::ExecuteBuffer(
            static_cast<lua::ValueStack*>(state), static_cast<const char*>(output),
            decodedBytes, chunkName);
        if (heap != nullptr) {
            // This provider's lower runtime boundary is not replaced here.
            ::nfs::memory::runtime::Release(heap);
        }
    } else {
        status = lua::ChunkExecution::ExecuteBuffer(
            static_cast<lua::ValueStack*>(state), static_cast<const char*>(data), bytes, chunkName);
    }
    if (status == 0) {
        storage.scriptPrepared = 1;
    }
}

void GameplayHandler::ClearScript(void* state) {
    auto& storage = *static_cast<volatile GameplayHandler*>(this);
    if (storage.scriptPrepared != 0) {
        static_cast<lua::ValueStack*>(state)->PushString(Name());
        static_cast<lua::ValueStack*>(state)->PushNil();
        static_cast<lua::ValueStack*>(state)->SetTable(-10001);
        storage.scriptPrepared = 0;
    }
}

void GameplayHandler::InvalidateScript() {
    static_cast<volatile GameplayHandler*>(this)->scriptPrepared = 0;
}

void GameplayHandler::HandleMessage(void* message) {
    using ReadState = void* NFS_THISCALL(void*);
    void** const methods = *reinterpret_cast<void** volatile*>(message);
    void* const state = reinterpret_cast<ReadState*>(methods[1])(message);
    PrepareScript(state);
    static_cast<lua::ValueStack*>(state)->PushString(Name());
    static_cast<lua::ValueStack*>(state)->GetTable(-10001);
    static_cast<lua::ValueStack*>(state)->Push(-3);
    static_cast<lua::ValueStack*>(state)->Push(-5);
    static_cast<lua::ValueStack*>(state)->Push(-4);
    static_cast<lua::ValueStack*>(state)->Call(3, 0);
}

void GameplayHandler::Destroy() {
    auto& storage = *static_cast<volatile GameplayHandler*>(this);
    storage.object.vtable = NFS_AT(gameplayObjectInterfaceTables,
        __builtin_offsetof(::nfs::copy::GameplayObjectInterfaceTables, handler));
    void* const state = lua::LuaRuntime::Current()->Interpreter();
    ClearScript(state);
    object.Destroy();
}

}  // namespace nfs::race
