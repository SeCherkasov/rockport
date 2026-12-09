#include "game/lua/memory/state_teardown.h"

#include "game/lua/runtime/interpreter_memory_callbacks.h"
#include "core/original.h"
#include "game/lua/memory/thread_storage.h"
#include "game/lua/memory/upvalue.h"

namespace nfs::lua {
namespace {

struct RegistryMemory;

struct __attribute__((may_alias)) StateMemory {
    unsigned char unk_00[0x10];
    RegistryMemory* volatile registry;
    unsigned char unk_14[8];
    Value* volatile stackBase;
};

struct __attribute__((may_alias)) RegistryMemory {
    void* volatile buckets;
    unsigned char unk_04[4];
    unsigned volatile bucketCount;
    unsigned char unk_0c[0x0c];
    void* volatile scratch;
    unsigned volatile scratchBytes;
    unsigned char unk_20[4];
    unsigned volatile allocatedBytes;
};
static_assert(offsetof(StateMemory, registry) == 0x10);
static_assert(offsetof(StateMemory, stackBase) == 0x1c);
static_assert(offsetof(RegistryMemory, buckets) == 0);
static_assert(offsetof(RegistryMemory, bucketCount) == 8);
static_assert(offsetof(RegistryMemory, scratch) == 0x18);
static_assert(offsetof(RegistryMemory, scratchBytes) == 0x1c);
static_assert(offsetof(RegistryMemory, allocatedBytes) == 0x24);

StateMemory& Memory(ValueStack* state) {
    return *reinterpret_cast<StateMemory*>(state);
}

// The replaceable release target is read only after all four words are pending.
void __attribute__((naked, noipa)) Release(
    ValueStack*, void*, unsigned, unsigned) {
    asm volatile("push 16(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push 16(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push 16(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push 16(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "mov $" NFS_LUA_RELEASE_SLOT_ASM ",%%eax\n\tcall *(%%eax)\n\t"
                 "add $16,%%esp\n\t.cfi_adjust_cfa_offset -16\n\tret"
                 : : : "memory");
}

}  // namespace

void StateTeardown::Destroy(ValueStack* state) {
    ValueStack* volatile heldState = state;
    Value* const base = Memory(heldState).stackBase;
    OpenUpvalues::CloseAbove(heldState, base);

    RegistryMemory* registry = Memory(heldState).registry;
    if (registry != nullptr) {
        const volatile unsigned bucketBytes = registry->bucketCount << 2;
        void* const buckets = registry->buckets;
        if (buckets != nullptr) {
            Release(heldState, buckets, bucketBytes, 8);
            RegistryMemory* const accounting = Memory(heldState).registry;
            accounting->allocatedBytes = accounting->allocatedBytes - bucketBytes;
        }

        registry = Memory(heldState).registry;
        const volatile unsigned scratchBytes = registry->scratchBytes;
        void* const scratch = registry->scratch;
        if (scratch != nullptr) {
            Release(heldState, scratch, scratchBytes, 1);
            RegistryMemory* const accounting = Memory(heldState).registry;
            accounting->allocatedBytes = accounting->allocatedBytes - scratchBytes;
        }

        Memory(heldState).registry->scratch = nullptr;
        // The preceding store may alias the state registry cell.
        Memory(heldState).registry->scratchBytes = 0;
    }

    ThreadStorage::Of(heldState).ReleaseStacks(heldState);
    registry = Memory(heldState).registry;
    if (registry != nullptr) {
        Release(nullptr, registry, 0x90, 4);
    }
    Release(nullptr, heldState, 0x58, 3);
}

}  // namespace nfs::lua
