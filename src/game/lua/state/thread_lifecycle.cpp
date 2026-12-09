#include "game/lua/state/thread_lifecycle.h"

#include "game/lua/runtime/interpreter_memory_callbacks.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/lua/errors/runtime_error.h"
#include "game/lua/memory/state_teardown.h"
#include "game/lua/memory/thread_storage.h"
#include "game/lua/memory/upvalue.h"
#include "game/lua/state/protected_calls.h"
#include "game/lua/original_data/objects.h"

namespace nfs::lua {
namespace {
// Only creation/close fields are modeled. The complete allocation is 0x58;
// fields not initialized by the native constructor remain untouched.
struct __attribute__((may_alias)) ThreadFields {
    unsigned char unk_00[0x10];
    ThreadMemory* volatile shared;
    CallFrame* volatile current;
    unsigned char unk_18[4];
    Value* volatile values;
    unsigned volatile valueCapacity;
    unsigned char unk_24[4];
    CallFrame* volatile frames;
    unsigned short volatile frameCapacity;
    unsigned short volatile callDepth;
    unsigned char volatile unk_30;
    unsigned char volatile allowHook;
    unsigned char volatile hookMask;
    unsigned char unk_33;
    unsigned volatile hookPeriod;
    unsigned volatile hookCountdown;
    unsigned volatile unk_3c;
    unsigned volatile globalsKind;
    unsigned volatile globalsPayload;
    unsigned volatile openUpvalues;
    unsigned char unk_4c[4];
    unsigned volatile jumpRecord;
    unsigned volatile errorFunction;
};
static_assert(sizeof(ThreadFields) == 0x58);
static_assert(offsetof(ThreadFields, current) == 0x14);
static_assert(offsetof(ThreadFields, frames) == 0x28);
static_assert(offsetof(ThreadFields, allowHook) == 0x31);
static_assert(offsetof(ThreadFields, globalsKind) == 0x40);
static_assert(offsetof(ThreadFields, jumpRecord) == 0x50);
struct __attribute__((may_alias)) MainThreadStorage {
    unsigned char unk_00[0x3c];
    ValueStack* volatile mainThread;
};
static_assert(offsetof(MainThreadStorage, mainThread) == 0x3c);
ThreadFields& Fields(ValueStack* state) {
    return *reinterpret_cast<ThreadFields*>(state);
}

// 615743..61575C: the three outgoing words surround reset publications.
// Finalizers can inspect the borrowed packet through the protected callback.
int __attribute__((noipa, optimize("no-omit-frame-pointer")))
ResetAndRunFinalizers(ValueStack* main) {
    int status;
    asm volatile(
        "movl 40(%%esi),%%eax\n\tpushl $0\n\t"
        "movl %%eax,20(%%esi)\n\tmovl (%%eax),%%eax\n\t"
        "pushl $" NFS_ASM_CODE(6339088) "\n\tpushl %%esi\n\t"
        "movl %%eax,8(%%esi)\n\tmovl %%eax,12(%%esi)\n\t"
        "movw $0,46(%%esi)\n\tcall %P1\n\taddl $12,%%esp"
        : "=a"(status)
        : "i"(&ProtectedCalls::Run), "S"(main)
        : "ecx", "edx", "memory", "cc",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return status;
}
}  // namespace

ValueStack* ThreadLifecycle::Create(ValueStack* parent) {
    auto* const allocate = InterpreterMemoryCallbacks::CurrentResize();
    auto* thread = static_cast<ValueStack*>(allocate(parent, nullptr, 0, 0x58, 3));
    if (thread == nullptr && parent != nullptr) RuntimeError::Throw(parent, 4);
    if (parent != nullptr) {
        ThreadMemory* const accounting = Fields(parent).shared;
        accounting->allocatedBytes = accounting->allocatedBytes + 0x58u;
    }
    // A failed allocation without a parent still follows the native NULL writes.
    thread = ::nfs::Opaque(thread);
    InitializeFields(thread, parent);
    InitializeStacksAndGlobals(thread, parent);
    return thread;
}

void ThreadLifecycle::InitializeFields(ValueStack* thread, ValueStack* parent) {
    auto& fields = Fields(thread);
    fields.values = nullptr;
    fields.valueCapacity = 0;
    fields.jumpRecord = 0;
    fields.unk_3c = 0;
    fields.hookMask = 0;
    fields.unk_30 = 0;
    fields.hookPeriod = 0;
    fields.allowHook = 1;
    fields.hookCountdown = 0;
    fields.openUpvalues = 0;
    fields.frameCapacity = 0;
    fields.callDepth = 0;
    fields.current = nullptr;
    fields.frames = nullptr;
    fields.errorFunction = 0;
    fields.globalsKind = 0;
    fields.shared = Fields(::nfs::Opaque(parent)).shared;
}

void ThreadLifecycle::InitializeStacksAndGlobals(ValueStack* thread, ValueStack* parent) {
    ThreadStorage::Of(thread).InitializeStacks(parent);
    Fields(thread).globalsKind = Fields(parent).globalsKind;
    Fields(thread).globalsPayload = Fields(parent).globalsPayload;
}

void ThreadLifecycle::Close(ValueStack* state) {
    auto* shared = reinterpret_cast<MainThreadStorage*>(Fields(state).shared);
    ValueStack* const main = shared->mainThread;
    OpenUpvalues::CloseAbove(main, Fields(main).values);
    Fields(main).errorFunction = 0;
    while (ResetAndRunFinalizers(main) != 0) {}
    StateTeardown::Destroy(main);
}

}  // namespace nfs::lua
