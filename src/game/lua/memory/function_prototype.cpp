#include "game/lua/memory/function_prototype.h"

#include "game/lua/runtime/interpreter_memory_callbacks.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/lua/memory/thread_storage.h"
#include "game/lua/original_data/objects.h"

namespace nfs::lua {
void Throw_606980(void* state, int code);

namespace {

enum class PrototypeAllocation : int {
    LineNumbers = 2,
    Constants = 6,
    Locals = 7,
    UpvalueNames = 8,
    Instructions = 10,
    Prototype = 14,
    Nested = 15,
};

void AccountRelease(ValueStack* state, unsigned bytes) {
    if (state != nullptr) {
        ThreadMemory* const memory = ThreadStorage::Of(state).shared;
        memory->allocatedBytes = memory->allocatedBytes - bytes;
    }
}

void ReleaseArray(ValueStack* state, void* block, unsigned bytes,
                  PrototypeAllocation allocation) {
    if (block != nullptr) {
        InterpreterMemoryCallbacks::ReleaseKeepingResult(
            state, block, bytes, static_cast<int>(allocation));
        AccountRelease(state, bytes);
    }
}

}  // namespace

FunctionPrototype* FunctionPrototype::Create(ValueStack* state) {
    // Native holds the incoming state across the allocation callback.
    ValueStack* volatile heldState = state;
    auto* const prototype = static_cast<FunctionPrototype*>(
        InterpreterMemoryCallbacks::CurrentResize()(state, nullptr, 0, 0x48, 14));
    ValueStack* const owner = heldState;
    if (prototype == nullptr) {
        if (owner != nullptr) Throw_606980(owner, 4);
    } else if (owner != nullptr) {
        ThreadMemory* const memory = ThreadStorage::Of(owner).shared;
        memory->allocatedBytes = memory->allocatedBytes + 0x48u;
    }

    // Preserve the measured store order and leave +0..7 and +0x40 alone.
    // Null allocation with no state still follows this clearing path.
    prototype->constants = nullptr;
    prototype->constantCount = 0;
    prototype->nested = nullptr;
    prototype->nestedCount = 0;
    prototype->instructions = nullptr;
    prototype->instructionCount = 0;
    prototype->lineNumberCount = 0;
    prototype->upvalueNameCount = 0;
    auto* const tail = static_cast<volatile unsigned char*>(prototype->unk_3c);
    tail[8] = 0;
    prototype->upvalueNames = nullptr;
    tail[9] = 0;
    tail[10] = 0;
    tail[11] = 0;
    prototype->lineNumbers = nullptr;
    prototype->localCount = 0;
    prototype->locals = nullptr;
    *reinterpret_cast<volatile unsigned*>(prototype->unk_3c) = 0;
    *reinterpret_cast<volatile unsigned*>(prototype->unk_20) = 0;
    return prototype;
}

unsigned FunctionPrototype::Release(ValueStack* state) {
    // Each count precedes its pointer. Following arrays remain live until
    // their stage: a release callback may change the remaining fields.
    const unsigned instructionsToRelease = instructionCount;
    unsigned* const instructionBlock = instructions;
    ReleaseArray(state, instructionBlock, instructionsToRelease * 4u,
                 PrototypeAllocation::Instructions);

    const unsigned nestedToRelease = nestedCount;
    FunctionPrototype** const nestedBlock = nested;
    ReleaseArray(state, nestedBlock, nestedToRelease * 4u,
                 PrototypeAllocation::Nested);

    const unsigned constantsToRelease = constantCount;
    Value* const constantBlock = constants;
    ReleaseArray(state, constantBlock, constantsToRelease * 8u,
                 PrototypeAllocation::Constants);

    const unsigned linesToRelease = lineNumberCount;
    int* const lineBlock = lineNumbers;
    ReleaseArray(state, lineBlock, linesToRelease * 4u,
                 PrototypeAllocation::LineNumbers);

    const unsigned localsToRelease = localCount;
    PrototypeLocalVariable* const localBlock = locals;
    ReleaseArray(state, localBlock, localsToRelease * 12u,
                 PrototypeAllocation::Locals);

    const unsigned namesToRelease = upvalueNameCount;
    PrototypeName** const nameBlock = upvalueNames;
    ReleaseArray(state, nameBlock, namesToRelease * 4u,
                 PrototypeAllocation::UpvalueNames);

    const unsigned residue = InterpreterMemoryCallbacks::ReleaseKeepingResult(
        state, this, 0x48, static_cast<int>(PrototypeAllocation::Prototype));
    AccountRelease(state, 0x48);
    return residue;
}

// Both incoming pointers are held before the first release in native615320.
unsigned FreeProto_615320(ValueStack* state, FunctionPrototype* prototype) {
    return prototype->Release(state);
}

void* NewProto_6152b0(void* state) {
    return FunctionPrototype::Create(static_cast<ValueStack*>(state));
}

}  // namespace nfs::lua

NFS_BIND_CODE(0x006152b0, nfs::lua::NewProto_6152b0);
NFS_DIAGNOSTIC_CODE(0x006152b0, nfs::lua::NewProto_6152b0);
NFS_BIND_CODE(0x00615320, nfs::lua::FreeProto_615320);
NFS_DIAGNOSTIC_CODE(0x00615320, nfs::lua::FreeProto_615320);
