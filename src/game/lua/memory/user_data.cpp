#include "game/lua/memory/user_data.h"

#include "game/lua/runtime/interpreter_memory_callbacks.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/lua/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::lua {
void RunError_613880(void*, const char*, ...);
void Throw_606980(void*, int);

namespace {
// These views describe only fields used by userdata publication.
struct __attribute__((may_alias)) UserDataRegistry {
    unsigned char unk_00[0x10];
    UserData* volatile head;
    unsigned char unk_14[0x10];
    unsigned volatile allocatedBytes;
    unsigned char unk_28[0x10];
    void* volatile defaultMetatable;
};
static_assert(offsetof(UserDataRegistry, head) == 0x10);
static_assert(offsetof(UserDataRegistry, allocatedBytes) == 0x24);
static_assert(offsetof(UserDataRegistry, defaultMetatable) == 0x38);

struct __attribute__((may_alias)) UserDataState {
    unsigned char unk_00[0x10];
    UserDataRegistry* volatile registry;
};
static_assert(offsetof(UserDataState, registry) == 0x10);

UserDataRegistry* Registry(ValueStack* state) {
    return reinterpret_cast<UserDataState*>(state)->registry;
}

// Read the replaceable allocator only after all five native words are pending.
UserData* __attribute__((naked, noipa)) Allocate(ValueStack*, unsigned) {
    asm volatile("mov 4(%%esp),%%eax\n\tmov 8(%%esp),%%edx\n\t"
                 "push $0x10\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push $0\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push $0\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "mov $" NFS_LUA_RESIZE_SLOT_ASM ",%%eax\n\tcall *(%%eax)\n\t"
                 "add $20,%%esp\n\t.cfi_adjust_cfa_offset -20\n\tret"
                 : :);
}
}  // namespace

UserData* UserData::Create(ValueStack* state, unsigned size) {
    ValueStack* volatile heldState = state;
    const volatile unsigned heldSize = size;
    const unsigned bytes = heldSize + 0x10u;
    UserData* block = nullptr;
    if (bytes != 0) {
        bool counted = true;
        if (bytes < 0xfffffffdu) {
            block = Allocate(heldState, bytes);
            if (block == nullptr) {
                if (heldState != nullptr) {
                    Throw_606980(heldState, 4);
                    __builtin_unreachable();
                }
                counted = false;
            }
        } else {
            RunError_613880(heldState,
                reinterpret_cast<const char*>(NFS_AT(rdata_008A439C)));
        }
        if (counted && heldState != nullptr) {
            UserDataRegistry* const registry = Registry(heldState);
            registry->allocatedBytes = registry->allocatedBytes + bytes;
        }
    }

    block = Opaque(block);
    block->payloadSize = heldSize;
    block->mark = 2;
    block->kind = 7;
    block->metatable = Registry(heldState)->defaultMetatable;
    block->next = Registry(heldState)->head;
    Registry(heldState)->head = block;
    return block;
}

}  // namespace nfs::lua
