#include "game/lua/memory/block_allocator.h"

#include "core/original.h"
#include "game/lua/original_data/objects.h"
#include "game/lua/runtime/interpreter_memory_callbacks.h"
#include "core/original_data/shared/objects.h"

namespace nfs::lua {
void RunError_613880(void*, const char*, ...);
void Throw_606980(void*, int);

namespace {
struct __attribute__((may_alias)) AllocationRegistry {
    unsigned char unk_00[0x24];
    unsigned volatile allocatedBytes;
};
struct __attribute__((may_alias)) AllocationState {
    unsigned char unk_00[0x10];
    AllocationRegistry* volatile registry;
};
static_assert(offsetof(AllocationRegistry, allocatedBytes) == 0x24);
static_assert(offsetof(AllocationState, registry) == 0x10);

AllocationRegistry* Registry(ValueStack* state) {
    return reinterpret_cast<AllocationState*>(state)->registry;
}

// Every forwarded word is pending before the replaceable callback is read.
void __attribute__((naked, noipa)) Release(
    ValueStack*, void*, unsigned, unsigned) {
    asm volatile("push 16(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push 16(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push 16(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push 16(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "mov $" NFS_LUA_RELEASE_SLOT_ASM ",%%eax\n\tcall *(%%eax)\n\t"
                 "add $16,%%esp\n\t.cfi_adjust_cfa_offset -16\n\tret"
                 ::: "memory");
}

void* __attribute__((naked, noipa)) ResizeBlock(
    ValueStack*, void*, unsigned, unsigned, unsigned) {
    asm volatile("push 20(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push 20(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push 20(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push 20(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push 20(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "mov $" NFS_LUA_RESIZE_SLOT_ASM ",%%eax\n\tcall *(%%eax)\n\t"
                 "add $20,%%esp\n\t.cfi_adjust_cfa_offset -20\n\tret"
                 ::: "memory");
}
}  // namespace

void* BlockAllocator::Resize(ValueStack*, void*, unsigned, unsigned, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&BlockAllocator::ResizeArguments) : "memory");
}

void* BlockAllocator::ResizeArguments(volatile unsigned* packet) {
    const volatile unsigned wanted = packet[3];
    const volatile unsigned was = packet[2];
    ValueStack* volatile state;
    void* answer;

    if (wanted == 0) {
        void* const block = reinterpret_cast<void*>(packet[1]);
        if (block == nullptr) {
            return nullptr;
        }
        const unsigned kind = packet[4];
        state = reinterpret_cast<ValueStack*>(packet[0]);
        Release(state, block, was, kind);
        answer = nullptr;
    } else {
        state = reinterpret_cast<ValueStack*>(packet[0]);
        if (wanted >= 0xfffffffdu) {
            RunError_613880(state,
                reinterpret_cast<const char*>(NFS_AT(rdata_008A439C)));
            // A returning error callback can replace the original block word.
            answer = reinterpret_cast<void*>(packet[1]);
        } else {
            const unsigned kind = packet[4];
            void* const block = reinterpret_cast<void*>(packet[1]);
            answer = ResizeBlock(state, block, was, wanted, kind);
            if (answer == nullptr) {
                if (state != nullptr) {
                    Throw_606980(state, 4);
                    __builtin_unreachable();
                }
                return nullptr;
            }
        }
    }

    if (state != nullptr) {
        AllocationRegistry* const before = Registry(state);
        before->allocatedBytes = before->allocatedBytes - was;
        // The subtraction may alias the state registry cell itself.
        AllocationRegistry* const after = Registry(state);
        after->allocatedBytes = after->allocatedBytes + wanted;
    }
    return answer;
}

void* BlockAllocator::AllocatePrototypeBlock(ValueStack* state) {
    // EAX becomes a held native ESI before the replaceable allocator callback.
    asm volatile("" : "+r"(state) : : "memory");
    const auto callback = InterpreterMemoryCallbacks::CurrentResize();
    void* const block = callback(state, nullptr, 0, 0x58, 3);
    if (block == nullptr) {
        if (state == nullptr) return nullptr;
        Throw_606980(state, 4);
    }
    if (state != nullptr) {
        AllocationRegistry* const registry = Registry(state);
        registry->allocatedBytes = registry->allocatedBytes + 0x58u;
    }
    return block;
}

}  // namespace nfs::lua
