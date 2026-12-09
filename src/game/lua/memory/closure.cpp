#include "game/lua/state/call_frame_storage.h"
#include "game/lua/memory/closure.h"
#include "game/lua/runtime/interpreter_memory_callbacks.h"
#include "game/lua/memory/block_allocator.h"

#include <bit>
#include "core/opaque.h"
#include "core/original.h"
#include "game/lua/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::lua {
void RunError_613880(void*, const char*, ...);
void Throw_606980(void*, int);

namespace {
template<class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
void* Offset(void* base, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(base) + offset);
}
ValueStack* StateWord(volatile unsigned* packet) {
    return reinterpret_cast<ValueStack*>(packet[0]);
}

// The allocator target is read only after its native five words are pending.
void* __attribute__((naked, noipa)) AllocateNative(ValueStack*, unsigned) {
    asm volatile("mov 4(%%esp),%%eax\n\tmov 8(%%esp),%%edx\n\t"
                 "push $0xc\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push $0\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push $0\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "mov $" NFS_LUA_RESIZE_SLOT_ASM ",%%eax\n\tcall *(%%eax)\n\t"
                 "add $20,%%esp\n\t.cfi_adjust_cfa_offset -20\n\tret"
                 : :);
}
}

LuaClosure* LuaClosure::Create(ValueStack*, int, const Value*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&LuaClosure::CreateArguments));
}
LuaClosure* LuaClosure::CreateArguments(volatile unsigned* packet) {
    ValueStack* const state = StateWord(packet);
    const unsigned count = packet[1];
    auto* const result = static_cast<LuaClosure*>(
        BlockAllocator::Resize(state, nullptr, 0, count * 4u + 0x18u, 0xc));
    void* const environment = reinterpret_cast<void*>(packet[2]);
    result->header.isNative = 0;
    const unsigned first = At<unsigned>(environment, 0);
    At<unsigned>(result, 0x10) = first;
    const unsigned second = At<unsigned>(environment, 4);
    result->header.upvalueCount = static_cast<unsigned char>(count);
    At<unsigned>(result, 0x14) = second;
    return result;
}

NativeClosure* NativeClosure::Create(ValueStack*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&NativeClosure::CreateArguments));
}
NativeClosure* NativeClosure::CreateArguments(volatile unsigned* packet) {
    const unsigned count = packet[1];
    const unsigned bytes = count * 8u + 0x10u;
    NativeClosure* result = nullptr;
    if (bytes != 0) {
        ValueStack* const state = StateWord(packet);
        bool counted = true;
        if (bytes < 0xfffffffdu) {
            result = static_cast<NativeClosure*>(AllocateNative(state, bytes));
            if (result == nullptr) {
                if (state != nullptr) {
                    Throw_606980(state, 4);
                    __builtin_unreachable();
                }
                counted = false;
            }
        } else {
            RunError_613880(state, reinterpret_cast<const char*>(NFS_AT(rdata_008A439C)));
        }
        if (counted && state != nullptr) {
            void* const shared = At<void*>(state, 0x10);
            At<unsigned>(shared, 0x24) = At<unsigned>(shared, 0x24) + bytes;
        }
    }
    result = Opaque(result);
    result->header.upvalueCount = static_cast<unsigned char>(count);
    result->header.isNative = 1;
    return result;
}

void NativeClosure::Push(ValueStack*, void*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&NativeClosure::PushArguments));
}
void NativeClosure::PushArguments(volatile unsigned* packet) {
    const unsigned count = packet[2];
    ValueStack* const state = StateWord(packet);
    NativeClosure* const closure = Create(state, std::bit_cast<int>(count));
    // The factory may have changed the caller's original function cell.
    closure->function = reinterpret_cast<void*>(packet[1]);
    At<Value*>(state, 8) = static_cast<Value*>(
        Offset(At<Value*>(state, 8), (0u - count) << 3));
    for (unsigned left = count; left != 0; --left) {
        void* const source = Offset(At<Value*>(state, 8), (left - 1u) * 8u);
        void* const destination = Offset(closure, 0x10u + (left - 1u) * 8u);
        At<unsigned>(destination, 0) = At<unsigned>(source, 0);
        At<unsigned>(destination, 4) = At<unsigned>(source, 4);
    }
    Value* const top = At<Value*>(state, 8);
    At<NativeClosure*>(top, 4) = closure;
    At<unsigned>(top, 0) = 6;
    At<Value*>(state, 8) = static_cast<Value*>(Offset(At<Value*>(state, 8), 8));
}

int NativeClosure::PushUpvalues(ValueStack*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&NativeClosure::PushUpvalueArguments));
}
int NativeClosure::PushUpvalueArguments(volatile unsigned* packet) {
    ValueStack* const state = StateWord(packet);
    Value* const base = At<Value*>(state, 0xc);
    const unsigned top = At<unsigned>(state, 8);
    const unsigned limit = At<unsigned>(state, 0x18);
    NativeClosure* const closure = At<NativeClosure*>(base, 0xfffffffcu);
    const unsigned count = closure->header.upvalueCount;
    const unsigned room = count + 0x14u;
    if (std::bit_cast<int>(limit - top) <= static_cast<int>(room * 8u)) {
        CallFrameStorage::GrowValues(state, static_cast<int>(room));
    }
    void* source = Offset(closure, 0x10);
    for (unsigned left = count; left != 0; --left) {
        const unsigned first = At<unsigned>(source, 0);
        Value* const destination = At<Value*>(state, 8);
        At<unsigned>(destination, 0) = first;
        const unsigned second = At<unsigned>(source, 4);
        At<unsigned>(destination, 4) = second;
        At<Value*>(state, 8) = static_cast<Value*>(Offset(At<Value*>(state, 8), 8));
        source = Offset(source, 8);
    }
    return static_cast<int>(count);
}

const char* Closure::ResolveUpvalue(ValueStack* state, int number, Value** output, int index) {
    void* const value = index > 0
        ? Offset(At<Value*>(state, 0xc), (static_cast<unsigned>(index) - 1u) * 8u)
        : state->PseudoIndex(index);
    if (At<unsigned>(value, 0) != 6) return nullptr;
    Closure* const closure = At<Closure*>(value, 4);
    if (closure->isNative != 0) {
        if (number > static_cast<int>(closure->upvalueCount)) return nullptr;
        *reinterpret_cast<Value* volatile*>(output) = static_cast<Value*>(
            Offset(closure, static_cast<unsigned>(number) * 8u + 8u));
        return reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
    }
    FunctionPrototype* const prototype = reinterpret_cast<LuaClosure*>(closure)->prototype;
    if (number > At<int>(prototype, 0x24)) return nullptr;
    void* const holder = At<void*>(closure, static_cast<unsigned>(number) * 4u + 0x14u);
    Value* const captured = At<Value*>(holder, 8);
    *reinterpret_cast<Value* volatile*>(output) = captured;
    // The output may alias the held prototype's names cell.
    void* const names = At<void*>(prototype, 0x1c);
    void* const name = At<void*>(names, (static_cast<unsigned>(number) - 1u) * 4u);
    return static_cast<const char*>(Offset(name, 0x10));
}

}  // namespace nfs::lua
