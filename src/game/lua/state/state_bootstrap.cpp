#include "game/lua/state/state_bootstrap.h"

#include "game/lua/runtime/interpreter_memory_callbacks.h"
#include "core/original.h"
#include "core/hook.h"
#include "game/lua/errors/runtime_error.h"
#include "game/lua/memory/thread_storage.h"
#include "game/lua/state/metamethod_registry.h"
#include "game/lua/strings/interned_string.h"
#include "game/lua/tables/table_storage.h"
#include "game/lua/original_data/objects.h"

namespace nfs::lua {

struct __attribute__((may_alias)) BootstrapTable {
    unsigned volatile kind;
    TableStorage* volatile table;
};
// Only fields touched by startup are named; the allocation remains 0x90 bytes.
struct __attribute__((may_alias)) BootstrapStorage {
    InternedString** volatile strings;
    unsigned volatile stringCount;
    unsigned volatile stringCapacity;
    unsigned volatile unk_0c;
    unsigned volatile unk_10;
    unsigned volatile unk_14;
    unsigned volatile unk_18;
    unsigned volatile unk_1c;
    unsigned volatile collectionThreshold;
    unsigned volatile allocatedBytes;
    unsigned volatile panic;
    BootstrapTable defaultTable;
    BootstrapTable registry;
    ValueStack* volatile mainThread;
    unsigned volatile unk_40;
    unsigned char unk_44[4];
    unsigned volatile unk_48;
    unsigned char unk_4c[4];
    unsigned volatile unk_50;
};
static_assert(offsetof(BootstrapStorage, collectionThreshold) == 0x20);
static_assert(offsetof(BootstrapStorage, allocatedBytes) == 0x24);
static_assert(offsetof(BootstrapStorage, panic) == 0x28);
static_assert(offsetof(BootstrapStorage, defaultTable) == 0x2c);
static_assert(offsetof(BootstrapStorage, registry) == 0x34);
static_assert(offsetof(BootstrapStorage, mainThread) == 0x3c);
static_assert(offsetof(BootstrapStorage, unk_50) == 0x50);
namespace {
struct __attribute__((may_alias)) BootstrapState {
    unsigned char unk_00[0x10];
    BootstrapStorage* volatile shared;
};
BootstrapState& Startup(ValueStack* state) {
    return *reinterpret_cast<BootstrapState*>(state);
}

// The three table creations, string-table resize, event names and fixed string
// share a 15-word outgoing packet. Publications occur between its pushes.
unsigned __attribute__((noipa, optimize("no-omit-frame-pointer")))
CreateInitialObjects(ValueStack* state) {
    unsigned accounting;
    asm volatile(
        "movl 16(%%esi),%%eax\n\tmovl $5,52(%%eax)\n\t"
        "movl 16(%%esi),%%edi\n\tpushl $0\n\tpushl $0\n\t"
        "addl $52,%%edi\n\tpushl %%esi\n\tmovl $5,(%%edi)\n\tcall %P1\n\t"
        "movl %%eax,4(%%edi)\n\tmovl 16(%%esi),%%ecx\n\t"
        "movl 56(%%ecx),%%eax\n\tpushl $4\n\tpushl $0\n\t"
        "movl %%eax,8(%%eax)\n\tpushl %%esi\n\tmovl $5,64(%%esi)\n\tcall %P1\n\t"
        "movl %%eax,68(%%esi)\n\tmovl 16(%%esi),%%ebx\n\t"
        "pushl $4\n\tpushl $4\n\taddl $44,%%ebx\n\tpushl %%esi\n\t"
        "movl $5,(%%ebx)\n\tcall %P1\n\tpushl $32\n\tpushl %%esi\n\t"
        "movl %%eax,4(%%ebx)\n\tcall %P2\n\tpushl %%esi\n\tcall %P3\n\t"
        "pushl $17\n\tpushl %4\n\tpushl %%esi\n\tcall %P5\n\t"
        "movb 5(%%eax),%%dl\n\taddl $5,%%eax\n\torb $16,%%dl\n\tmovb %%dl,(%%eax)\n\t"
        "movl 16(%%esi),%%edx\n\tmovl 36(%%edx),%%eax\n\taddl $60,%%esp"
        : "=a"(accounting)
        : "i"(&TableStorage::Create), "i"(&InternedStringTable::Resize),
          "i"(&MetamethodRegistry::InitializeEventNames),
          "i"(&::nfs::copy::raw::rdata_008A4668[0]), "i"(&InternedString::Intern),
          "S"(state)
        : "ebx", "edi", "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return accounting;
}
}  // namespace

void StateBootstrap::PublishStorage() {
    Startup(state_).shared = storage_;
    storage_->mainThread = state_;
    storage_->collectionThreshold = 0;
    storage_->stringCapacity = 0;
    storage_->stringCount = 0;
    storage_->strings = nullptr;
    Startup(state_).shared->registry.kind = 0;
    Startup(state_).shared->defaultTable.kind = 0;
    storage_->unk_18 = 0;
    storage_->unk_1c = 0;
    storage_->panic = reinterpret_cast<unsigned>(&DefaultPanic);
    storage_->unk_0c = 0;
    storage_->unk_10 = 0;
    storage_->unk_14 = 0;
    storage_->unk_40 = 0;
    storage_->unk_48 = 0;
    storage_->unk_50 = 0;
    storage_->allocatedBytes = 0xe8;
}

// Native 0x00607780: the initial panic policy returns zero without an action.
unsigned StateBootstrap::DefaultPanic(ValueStack*) { return 0; }

void StateBootstrap::BuildInitialObjects() {
    ThreadStorage::Of(state_).InitializeStacks(state_);
    const unsigned accounting = CreateInitialObjects(state_);
    storage_->collectionThreshold = accounting << 2;
}

void StateBootstrap::InitializeIncoming(volatile unsigned* arguments) {
    auto* const allocate = InterpreterMemoryCallbacks::CurrentResize();
    auto* const storage = static_cast<BootstrapStorage*>(
        allocate(nullptr, nullptr, 0, 0x90, 4));
    // The original state cell is borrowed across the allocator callback.
    auto* const state = reinterpret_cast<ValueStack*>(arguments[0]);
    if (storage == nullptr) RuntimeError::Throw(state, 4);
    StateBootstrap bootstrap{state, storage};
    bootstrap.PublishStorage();
    bootstrap.BuildInitialObjects();
}

}  // namespace nfs::lua

NFS_BIND_CODE(0x00607780, nfs::lua::StateBootstrap::DefaultPanic);
NFS_DIAGNOSTIC_CODE(0x00607780, nfs::lua::StateBootstrap::DefaultPanic);
