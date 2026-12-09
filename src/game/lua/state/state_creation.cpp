#include "game/lua/state/state_creation.h"
#include "game/lua/state/state_control.h"

#include "game/lua/memory/block_allocator.h"
#include "game/lua/memory/state_teardown.h"
#include "game/lua/state/protected_calls.h"
#include "game/lua/state/state_bootstrap.h"

namespace nfs::lua {
namespace {
// Only fields written before bootstrap are described. The skipped cells are
// deliberately left untouched, rather than zeroing the entire allocation.
struct __attribute__((may_alias)) EmptyState {
    unsigned unk_00;
    unsigned char kind;
    unsigned char marked;
    unsigned char unk_06[0xa];
    SharedValues* shared;
    unsigned unk_14;
    unsigned unk_18;
    unsigned unk_1c;
    unsigned unk_20;
    unsigned unk_24;
    unsigned unk_28;
    unsigned short unk_2c;
    unsigned short unk_2e;
    unsigned char unk_30;
    unsigned char unk_31;
    unsigned char unk_32;
    unsigned char unk_33;
    unsigned unk_34;
    unsigned unk_38;
    unsigned unk_3c;
    Value globals;
    unsigned unk_48;
    unsigned unk_4c;
    unsigned unk_50;
    unsigned unk_54;
};
static_assert(sizeof(EmptyState) == 0x58);
static_assert(offsetof(EmptyState, kind) == 4);
static_assert(offsetof(EmptyState, marked) == 5);
static_assert(offsetof(EmptyState, shared) == 0x10);
static_assert(offsetof(EmptyState, unk_2c) == 0x2c);
static_assert(offsetof(EmptyState, unk_30) == 0x30);
static_assert(offsetof(EmptyState, globals) == 0x40);
static_assert(offsetof(EmptyState, unk_54) == 0x54);
}  // namespace

void StateCreation::InitializeEmpty(ValueStack* state) {
    auto& empty = *reinterpret_cast<volatile EmptyState*>(state);
    empty.kind = 8;
    empty.marked = 0;
    empty.unk_4c = 0;
    empty.unk_00 = 0;
    StateControl::Reset(state);
    empty.shared = nullptr;
}

ValueStack* StateCreation::Create() {
    // This fixed-size, null-state path neither throws on allocation failure
    // nor updates a state's accounting, matching the raw allocation callback.
    auto* const state = static_cast<ValueStack*>(
        BlockAllocator::Resize(nullptr, nullptr, 0, sizeof(EmptyState), 3));
    if (state == nullptr) return nullptr;

    InitializeEmpty(state);
    if (ProtectedCalls::Run(state, &StateBootstrap::Initialize, nullptr) != 0) {
        StateTeardown::Destroy(state);
        return nullptr;
    }
    return state;
}

}  // namespace nfs::lua
