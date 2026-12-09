#include "game/lua/parser/binary_prototype_sections.h"
#include "game/lua/runtime/interpreter_memory_callbacks.h"
#include "game/lua/input/binary_prototype_loading.h"
#include "game/lua/input/binary_prototype_names.h"
#include "game/lua/errors/runtime_error.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/lua/original_data/objects.h"

namespace nfs::lua {
void RunError_613880(void*, const char*, ...);
namespace {
struct __attribute__((may_alias)) LocalVariable {
    void* volatile name;
    int volatile firstInstruction;
    int volatile lastInstruction;
};
static_assert(sizeof(LocalVariable) == 0x0c);
struct __attribute__((may_alias)) AllocationRegistry {
    unsigned char unk_00[0x24];
    unsigned volatile bytes;
};
struct __attribute__((may_alias)) AllocationState {
    unsigned char unk_00[0x10];
    AllocationRegistry* volatile registry;
};
static_assert(offsetof(AllocationRegistry, bytes) == 0x24);
static_assert(offsetof(AllocationState, registry) == 0x10);

// All five words precede the replaceable allocator target load.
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

// The destination array is reloaded while the recursive call's two words remain pending.
void __attribute__((noipa, optimize("no-omit-frame-pointer"))) ReadNested(
    BinaryChunkLoadState* load, FunctionPrototype* prototype, unsigned index) {
    asm volatile("mov %[load],%%esi\n\t"
        "mov %[prototype],%%ebx\n\tmov %[index],%%edi\n\t"
        "mov 32(%%ebx),%%ecx\n\tpush %%ecx\n\tpush %%esi\n\t"
        "call %P[target]\n\tmov 16(%%ebx),%%edx\n\t"
        "add $8,%%esp\n\tmov %%eax,(%%edx,%%edi,4)"
        :: [load] "m"(load), [prototype] "m"(prototype), [index] "m"(index),
           [target] "i"(&BinaryPrototypeLoading::LoadPrototype)
        : "eax", "ecx", "edx", "ebx", "esi", "edi", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
}  // namespace

struct __attribute__((may_alias)) BinaryPrototypeSections::Arguments {
    BinaryChunkLoadState* volatile load;
    FunctionPrototype* volatile prototype;
};

void* BinaryPrototypeSections::AllocateVector(
    ValueStack* state, unsigned bytes, int kind) {
    if (bytes == 0) return nullptr;
    void* block = nullptr;
    if (::nfs::Opaque(bytes) < 0xfffffffdu) {
        block = Allocate(state, nullptr, 0, bytes, kind);
        if (block == nullptr) {
            if (state != nullptr) RuntimeError::Throw(state, 4);
            return nullptr;
        }
    } else {
        using Error = void(void*, const char*, ...);
        ::nfs::Named<Error>(&RunError_613880)(state,
            reinterpret_cast<const char*>(NFS_AT(rdata_008A439C)));
    }
    if (state != nullptr) {
        auto* const registry = reinterpret_cast<AllocationState*>(state)->registry;
        registry->bytes = registry->bytes + bytes;
    }
    return block;
}

void BinaryPrototypeSections::ReadInstructionArguments(Arguments* incoming) {
    ReadWordVector(incoming, true);
}
void BinaryPrototypeSections::ReadLineArguments(Arguments* incoming) {
    ReadWordVector(incoming, false);
}
void BinaryPrototypeSections::ReadWordVector(Arguments* incoming, bool instructions) {
    BinaryChunkLoadState* const heldLoad = incoming->load;
    const int count = BinaryChunkReader::ReadInteger(heldLoad);
    ValueStack* const state = heldLoad->state;
    void* const block = AllocateVector(state, static_cast<unsigned>(count) * 4u,
                                     instructions ? 10 : 2);
    // Both original formals are read again after the allocation/error callbacks.
    FunctionPrototype* const prototype = incoming->prototype;
    BinaryChunkLoadState* const load = incoming->load;
    if (instructions) {
        prototype->instructions = static_cast<unsigned*>(block);
        prototype->instructionCount = static_cast<unsigned>(count);
    } else {
        prototype->lineNumbers = static_cast<int*>(block);
        prototype->lineNumberCount = static_cast<unsigned>(count);
    }
    BinaryChunkReader::ReadVector(load, block, static_cast<unsigned>(count), 4);
}

void BinaryPrototypeSections::ReadLocals(
    BinaryChunkLoadState* load, FunctionPrototype* prototype) {
    const int count = BinaryChunkReader::ReadInteger(load);
    void* const locals = AllocateVector(load->state, static_cast<unsigned>(count) * 12u, 7);
    prototype->locals = static_cast<PrototypeLocalVariable*>(locals);
    prototype->localCount = static_cast<unsigned>(count);
    unsigned offset = 0;
    for (int remaining = count; remaining > 0; --remaining, offset += 12u) {
        void* const name = BinaryPrototypeNames::ReadString(load);
        reinterpret_cast<LocalVariable*>(reinterpret_cast<unsigned>(prototype->locals) + offset)->name = name;
        const int first = BinaryChunkReader::ReadInteger(load);
        reinterpret_cast<LocalVariable*>(reinterpret_cast<unsigned>(prototype->locals) + offset)->firstInstruction = first;
        const int last = BinaryChunkReader::ReadInteger(load);
        reinterpret_cast<LocalVariable*>(reinterpret_cast<unsigned>(prototype->locals) + offset)->lastInstruction = last;
    }
}

void BinaryPrototypeSections::ReadConstantsIncoming(
    BinaryChunkLoadState* load, FunctionPrototype* volatile* incomingPrototype) {
    const int count = BinaryChunkReader::ReadInteger(load);
    void* const constants = AllocateVector(load->state, static_cast<unsigned>(count) * 8u, 6);
    FunctionPrototype* prototype = *incomingPrototype;
    prototype->constants = static_cast<Value*>(constants);
    prototype->constantCount = static_cast<unsigned>(count);
    for (int index = 0; index < count; ++index) {
        auto* const slot = reinterpret_cast<volatile Value*>(
            reinterpret_cast<unsigned>(prototype->constants) + static_cast<unsigned>(index) * 8u);
        const unsigned kind = static_cast<unsigned>(BinaryChunkReader::ReadByte(load)) & 0xffu;
        if (kind == 0) {
            slot->kind = 0;
        } else if (kind == 3) {
            slot->kind = 3;
            const long double number = BinaryChunkReader::ReadNumber(load);
            *reinterpret_cast<volatile float*>(&slot->payload) = number;
        } else if (kind == 4) {
            slot->kind = 4;
            slot->payload = reinterpret_cast<unsigned>(BinaryPrototypeNames::ReadString(load));
        } else {
            using Error = void(void*, const char*, ...);
            const char* const name = load->name;
            ValueStack* const state = load->state;
            ::nfs::Named<Error>(&RunError_613880)(state,
                reinterpret_cast<const char*>(NFS_AT(rdata_008A44F8)), kind, name);
        }
    }
    const int nested = BinaryChunkReader::ReadInteger(load);
    void* const functions = AllocateVector(load->state, static_cast<unsigned>(nested) * 4u, 15);
    prototype = *incomingPrototype;
    prototype->nested = static_cast<FunctionPrototype**>(functions);
    prototype->nestedCount = static_cast<unsigned>(nested);
    for (int index = 0; index < nested; ++index) {
        ReadNested(load, prototype, static_cast<unsigned>(index));
    }
}
}  // namespace nfs::lua
