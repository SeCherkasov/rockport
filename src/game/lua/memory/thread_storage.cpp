#include "game/lua/memory/upvalue.h"
#include "game/lua/runtime/interpreter_memory_callbacks.h"
#include "game/lua/memory/thread_storage.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/lua/original_data/objects.h"

namespace nfs::lua {
void Throw_606980(void* state, int code);
void FreeStack_613b50();

namespace {
template <class T> T* Advance(T* pointer, unsigned bytes) {
    return reinterpret_cast<T*>(reinterpret_cast<unsigned>(pointer) + bytes);
}

void* AccountAllocation(ValueStack* parent, void* block, unsigned bytes) {
    if (block == nullptr) {
        if (parent != nullptr) Throw_606980(parent, 4);
        // A returning error callback still follows the native NULL path.
        return Opaque(static_cast<void*>(nullptr));
    }
    if (parent != nullptr) {
        ThreadMemory* const shared = ThreadStorage::Of(parent).shared;
        shared->allocatedBytes = shared->allocatedBytes + bytes;
    }
    return block;
}

// 613AAA..613ACB: the second allocation's pending words precede and
// straddle publication of the first allocation. Keep their actual cells.
__attribute__((naked, noipa)) void* PublishValuesAndAllocateFrames(
        ThreadStorage*, ValueStack*, void*) {
    asm volatile(
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 6,-8\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 7,-12\n\t"
        "movl 12(%%esp),%%esi\n\t"
        "movl 16(%%esp),%%edi\n\t"
        "movl 20(%%esp),%%eax\n\t"
        "pushl $11\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $192\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $0\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl %%eax,28(%%esi)\n\t"
        "movl %%eax,8(%%esi)\n\t"
        "addl $312,%%eax\n\t"
        "pushl $0\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl $45,32(%%esi)\n\t"
        "movl %%eax,24(%%esi)\n\t"
        "call *" NFS_LUA_RESIZE_SLOT_ASM "\n\t"
        "addl $20,%%esp\n\t.cfi_adjust_cfa_offset -20\n\t"
        "popl %%edi\n\t.cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : : "memory");
}

__attribute__((noipa)) void InitializeEntry(
        StackInitialization* answer, ThreadStorage* thread, ValueStack* parent) {
    *answer = thread->InitializeStacks(parent);
}

__attribute__((noipa)) unsigned ReleaseStacksEntry(
        ThreadStorage* thread, ValueStack* parent) {
    return thread->ReleaseStacks(parent);
}

// 613C49..613C69 keeps the close call's two words pending through both
// subsequent releases. The parent is borrowed from its incoming cell only
// after close; the thread was already held before that callback.
__attribute__((naked, noipa)) unsigned CloseAndReleaseThread(
        ThreadStorage*, ValueStack* const volatile*) {
    asm volatile(
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-8\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-12\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-16\n\t"
        "movl 16(%%esp),%%esi\n\t"
        "movl 20(%%esp),%%ebx\n\t"
        "movl 28(%%esi),%%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t"
        "movl (%%ebx),%%edi\n\t"
        "movl %%esi,%%eax\n\t"
        "movl %%edi,%%ecx\n\t"
        "call %c1\n\t"
        "pushl $3\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $88\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call *" NFS_LUA_RELEASE_SLOT_ASM "\n\t"
        "addl $24,%%esp\n\t.cfi_adjust_cfa_offset -24\n\t"
        "testl %%edi,%%edi\n\t"
        "jz 1f\n\t"
        "movl 16(%%edi),%%edi\n\t"
        "addl $-88,36(%%edi)\n\t"
        "1: popl %%edi\n\t.cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%ebx\n\t.cfi_restore 3\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : "i"(&OpenUpvalues::CloseAbove), "i"(&FreeStack_613b50) : "memory");
}
}  // namespace

ThreadStorage& ThreadStorage::Of(ValueStack* thread) {
    return *reinterpret_cast<ThreadStorage*>(thread);
}

StackInitialization ThreadStorage::InitializeStacks(ValueStack* parent) {
    auto* const allocate = InterpreterMemoryCallbacks::CurrentResize();
    void* const stack = AccountAllocation(parent,
        allocate(parent, nullptr, 0, 0x168, 6), 0x168);
    auto* const calls = static_cast<CallFrame*>(AccountAllocation(parent,
        PublishValuesAndAllocateFrames(this, parent, stack), 0xc0));
    current = calls;
    frames = calls;
    calls->state = 1;
    Value* const first = top;
    *reinterpret_cast<volatile unsigned*>(first) = 0;
    Value* const oldTop = top;
    CallFrame* initial = current;
    Value* const newTop = Advance(oldTop, 8);
    top = newTop;
    initial->base = newTop;
    initial = current;
    Value* const initialBase = initial->base;
    base = initialBase;
    Value* const currentTop = top;
    Value* const frameTop = Advance(currentTop, 0xa0);
    initial->top = frameTop;
    CallFrame* const firstFrame = frames;
    CallFrame* const end = Advance(firstFrame, 0xc0);
    frameCapacity = 8;
    endFrame = end;
    return {end, frameTop};
}

unsigned ThreadStorage::ReleaseStacks(ValueStack* parent) {
    const unsigned frameBytes = static_cast<unsigned>(frameCapacity) * 0x18u;
    CallFrame* const calls = frames;
    unsigned residue = reinterpret_cast<unsigned>(calls);
    if (calls != nullptr) {
        residue = InterpreterMemoryCallbacks::ReleaseKeepingResult(parent, calls, frameBytes, 0xb);
        if (parent != nullptr) {
            ThreadMemory* const memory = Of(parent).shared;
            residue = reinterpret_cast<unsigned>(memory);
            memory->allocatedBytes = memory->allocatedBytes - frameBytes;
        }
    }
    const unsigned valueBytes = valueCapacity << 3;
    Value* const stack = values;
    if (stack != nullptr) {
        residue = InterpreterMemoryCallbacks::ReleaseKeepingResult(parent, stack, valueBytes, 6);
        if (parent != nullptr) {
            ThreadMemory* const memory = Of(parent).shared;
            memory->allocatedBytes = memory->allocatedBytes - valueBytes;
        }
    }
    return residue;
}

unsigned ThreadStorage::ReleaseThread(ValueStack* const volatile& parentCell) {
    return CloseAndReleaseThread(this, &parentCell);
}

// Original register contracts; the value owner API above uses ordinary C++.
__attribute__((naked, noipa)) void StackInit_613a70() {
    asm volatile(
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-8\n\t"
        "subl $8,%%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
        "movl %%esp,%%ebx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t"
        "addl $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "movl 4(%%ebx),%%edx\n\t"
        "movl (%%ebx),%%eax\n\t"
        "movl $8,%%ecx\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "popl %%ebx\n\t.cfi_restore 3\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : "i"(&InitializeEntry) : "memory");
}

__attribute__((naked, noipa)) void FreeStack_613b50() {
    asm volatile(
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : "i"(&ReleaseStacksEntry) : "memory");
}

__attribute__((naked, noipa)) void FreeThread_613c40(ValueStack*, ValueStack*) {
    asm volatile(
        "movl 8(%%esp),%%eax\n\t"
        "leal 4(%%esp),%%edx\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : "i"(&CloseAndReleaseThread) : "memory");
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x00613a70, nfs::lua::StackInit_613a70);
NFS_DIAGNOSTIC_CODE(0x00613a70, nfs::lua::StackInit_613a70);
NFS_BIND_CODE(0x00613b50, nfs::lua::FreeStack_613b50);
NFS_DIAGNOSTIC_CODE(0x00613b50, nfs::lua::FreeStack_613b50);
NFS_BIND_CODE(0x00613c40, nfs::lua::FreeThread_613c40);
NFS_DIAGNOSTIC_CODE(0x00613c40, nfs::lua::FreeThread_613c40);
