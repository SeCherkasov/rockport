#include "game/lua/input/binary_prototype_names.h"

#include "game/lua/runtime/interpreter_memory_callbacks.h"
#include "game/lua/errors/runtime_error.h"
#include "game/lua/input/binary_chunk_reader.h"
#include "game/lua/memory/block_allocator.h"
#include "game/lua/memory/function_prototype.h"
#include "game/lua/strings/interned_string.h"
#include "core/original.h"
#include "game/lua/original_data/objects.h"

namespace nfs::lua {
void RunError_613880(void*, const char*, ...);

namespace {
struct __attribute__((may_alias)) NameBuffer {
    char* volatile bytes;
    unsigned volatile capacity;
};
static_assert(sizeof(NameBuffer) == 8);
static_assert(offsetof(NameBuffer, capacity) == 4);

struct __attribute__((may_alias)) AllocationState {
    unsigned char unk_00[0x10];
    InternedStringTable* volatile shared;
};
static_assert(offsetof(AllocationState, shared) == 0x10);

// The replaceable allocator sees the complete five-word native packet.
void* __attribute__((naked, noipa)) Allocate(
    ValueStack*, void*, unsigned, unsigned, int) {
    asm volatile("push 20(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push 20(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push 20(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push 20(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push 20(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "mov $" NFS_LUA_RESIZE_SLOT_ASM ",%%eax\n\tcall *(%%eax)\n\t"
                 "add $20,%%esp\n\t.cfi_adjust_cfa_offset -20\n\tret"
                 : : : "memory");
}
}  // namespace

PrototypeName* BinaryPrototypeNames::ReadString(BinaryChunkLoadState* load) {
    const unsigned size = BinaryChunkReader::ReadSize(load);
    if (size == 0) return nullptr;

    ValueStack* const state = load->state;
    auto* const buffer = static_cast<NameBuffer*>(load->buffer);
    const unsigned capacity = buffer->capacity;
    if (size > capacity) {
        const unsigned grown = size < 0x20u ? 0x20u : size;
        buffer->bytes = static_cast<char*>(BlockAllocator::Resize(
            state, buffer->bytes, capacity, grown, 1));
        buffer->capacity = grown;
    }
    char* const text = buffer->bytes;
    if (ChunkInputStream::Read(load->stream, text, size) != 0) {
        const char* const name = load->name;
        ValueStack* const currentState = load->state;
        RunError_613880(currentState,
            reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A4498)), name);
    }
    return reinterpret_cast<PrototypeName*>(
        InternedString::Intern(load->state, text, size - 1u));
}

PrototypeName** BinaryPrototypeNames::AllocateNames(ValueStack* state, unsigned bytes) {
    if (bytes == 0) return nullptr;
    void* block = nullptr;
    if (bytes < 0xfffffffdu) {
        block = Allocate(state, nullptr, 0, bytes, 8);
        if (block == nullptr) {
            if (state != nullptr) RuntimeError::Throw(state, 4);
            return nullptr;
        }
    } else {
        RunError_613880(state,
            reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A439C)));
    }
    if (state != nullptr) {
        auto* const shared = reinterpret_cast<AllocationState*>(state)->shared;
        shared->allocatedBytes = shared->allocatedBytes + bytes;
    }
    return static_cast<PrototypeName**>(block);
}

void BinaryPrototypeNames::ReadUpvalueArguments(volatile unsigned* cells) {
    auto* const load = reinterpret_cast<BinaryChunkLoadState*>(cells[0]);
    const int count = BinaryChunkReader::ReadInteger(load);
    if (count != 0) {
        auto* const incomingPrototype = reinterpret_cast<volatile unsigned char*>(cells[1]);
        const int expected = incomingPrototype[0x44];
        if (count != expected) {
            const char* const name = load->name;
            ValueStack* const state = load->state;
            RunError_613880(state,
                reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A44CC)),
                name, count, expected);
        }
    }

    ValueStack* const state = load->state;
    PrototypeName** const names = AllocateNames(state, static_cast<unsigned>(count) * 4u);
    // Allocation/error callbacks may replace the original prototype cell.
    auto* const prototype = reinterpret_cast<FunctionPrototype*>(cells[1]);
    prototype->upvalueNames = names;
    prototype->upvalueNameCount = static_cast<unsigned>(count);
    for (int index = 0; index < count; ++index) {
        auto* const currentLoad = reinterpret_cast<BinaryChunkLoadState*>(cells[0]);
        PrototypeName* const name = ReadString(currentLoad);
        auto* const slot = reinterpret_cast<PrototypeName* volatile*>(
            reinterpret_cast<unsigned>(prototype->upvalueNames) +
            static_cast<unsigned>(index) * 4u);
        *slot = name;
    }
}

void BinaryPrototypeNames::ReadUpvalues(BinaryChunkLoadState*, FunctionPrototype*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&ReadUpvalueArguments) : "memory");
}
}  // namespace nfs::lua
