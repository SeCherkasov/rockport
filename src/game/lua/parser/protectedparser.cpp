#include "game/lua/state/call_frame_storage.h"
#include "game/lua/parser/chunk_parser.h"
#include "game/lua/runtime/interpreter_memory_callbacks.h"
#include "game/lua/input/binary_prototype_loading.h"
#include "game/lua/state/protected_calls.h"

#include "game/lua/errors/runtime_error.h"
#include "game/lua/memory/closure.h"
#include "core/opaque.h"
#include "core/original.h"

namespace nfs::lua {

namespace {
struct __attribute__((may_alias)) ParserShared {
    unsigned char unk_00[0x24];
    unsigned volatile allocatedBytes;
};
struct __attribute__((may_alias)) ParserStack {
    unsigned char unk_00[8];
    Value* volatile top;
    unsigned char unk_0c[4];
    ParserShared* volatile shared;
    unsigned char unk_14[4];
    Value* volatile limit;
    Value* volatile stack;
    unsigned char unk_20[0x20];
    Value globals;
};
static_assert(offsetof(ParserShared, allocatedBytes) == 0x24);
static_assert(offsetof(ParserStack, top) == 8);
static_assert(offsetof(ParserStack, shared) == 0x10);
static_assert(offsetof(ParserStack, limit) == 0x18);
static_assert(offsetof(ParserStack, stack) == 0x1c);
static_assert(offsetof(ParserStack, globals) == 0x40);

volatile ParserStack& Stack(ValueStack* state) {
    // Later native null accesses must not erase earlier null-state branches.
    return *reinterpret_cast<volatile ParserStack*>(Opaque(state));
}
Value* Offset(Value* base, unsigned bytes) {
    return reinterpret_cast<Value*>(reinterpret_cast<unsigned>(base) + bytes);
}

// Only this fixed allocation packet belongs to the parser. The general
// resize API has additional accounting publications and is not equivalent.
LuaClosure* __attribute__((naked, noipa)) AllocateClosure(ValueStack*) {
    asm volatile("mov 4(%%esp),%%eax\n\t"
                 "push $12\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push $24\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push $0\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push $0\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "mov $" NFS_LUA_RESIZE_SLOT_ASM ",%%eax\n\tcall *(%%eax)\n\t"
                 "add $20,%%esp\n\t.cfi_adjust_cfa_offset -20\n\tret"
                 : : : "memory");
}

// Read the replaceable release hook after all four held words are pending.
void __attribute__((naked, noipa)) ReleaseBuffer(ValueStack*, void*, unsigned, int) {
    asm volatile("push 16(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push 16(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push 16(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push 16(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "mov $" NFS_LUA_RELEASE_SLOT_ASM ",%%eax\n\tcall *(%%eax)\n\t"
                 "add $16,%%esp\n\t.cfi_adjust_cfa_offset -16\n\tret"
                 : : : "memory");
}
}  // namespace

Value* ChunkParser::Parse(ValueStack* state, ChunkParserFrame* frame) {
    FunctionPrototype* prototype = nullptr;
    if (frame->binary != 0) {
        ChunkInputStream* const stream = frame->stream;
        prototype = BinaryPrototypeLoading::LoadChunk(state, stream, &frame->scratch);
    }

    LuaClosure* closure = AllocateClosure(state);
    if (closure == nullptr) {
        if (state != nullptr) RuntimeError::Throw(state, 4);
    } else if (state != nullptr) {
        ParserShared* const shared = Stack(state).shared;
        shared->allocatedBytes = shared->allocatedBytes + 24u;
    }

    // A null allocation without a state still reaches the native null write.
    auto& result = *static_cast<volatile LuaClosure*>(Opaque(closure));
    result.header.isNative = 0;
    const unsigned environmentKind = Stack(state).globals.kind;
    result.environment.kind = environmentKind;
    const unsigned environmentPayload = Stack(state).globals.payload;
    result.environment.payload = environmentPayload;
    result.header.upvalueCount = 0;
    result.prototype = prototype;

    volatile Value* const top = Stack(state).top;
    top->payload = reinterpret_cast<unsigned>(closure);
    top->kind = 6;
    Value* const limit = Stack(state).limit;
    Value* const freshTop = Stack(state).top;
    const unsigned available = reinterpret_cast<unsigned>(limit) -
                               reinterpret_cast<unsigned>(freshTop);
    if (__builtin_bit_cast(int, available) <= 8) CallFrameStorage::GrowValues(state, 1);
    Value* const afterGrow = Stack(state).top;
    Value* const nextTop = Offset(afterGrow, sizeof(Value));
    Stack(state).top = nextTop;
    return nextTop;
}

void ChunkParser::ReleaseScratch(ValueStack* state, ParserScratch& scratch) {
    void* const buffer = scratch.buffer;
    const unsigned bytes = scratch.bytes;
    if (buffer != nullptr) {
        ReleaseBuffer(state, buffer, bytes, 1);
        ParserShared* const shared = Stack(state).shared;
        shared->allocatedBytes = shared->allocatedBytes - bytes;
    }
    // The protected callback can retain the frame; these stores precede the
    // error object callback even when the buffer was already null.
    scratch.buffer = nullptr;
    scratch.bytes = 0;
}

int ChunkParser::RunProtected(ValueStack* state, ChunkInputStream* stream, int binary) {
    Value* const stack = Stack(state).stack;
    Value* const top = Stack(state).top;
    const unsigned savedTop = reinterpret_cast<unsigned>(top) -
                              reinterpret_cast<unsigned>(stack);
    ChunkParserFrame frame;
    frame.stream = stream;
    frame.binary = binary;
    frame.scratch.buffer = nullptr;
    frame.scratch.bytes = 0;
    const int status = ProtectedCalls::Run(
        state, reinterpret_cast<ProtectedCalls::Callback*>(&ChunkParser::Parse), &frame);
    ReleaseScratch(state, frame.scratch);
    if (status != 0) {
        Value* const freshStack = Stack(state).stack;
        RuntimeError::SetObject(status, Offset(freshStack, savedTop), state);
    }
    return status;
}

}  // namespace nfs::lua
