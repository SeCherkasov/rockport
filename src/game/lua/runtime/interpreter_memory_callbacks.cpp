#include "game/lua/runtime/interpreter_memory_callbacks.h"

#include "core/hook.h"

namespace nfs::lua {
// Native 0x006073B8 and 0x006073BD publish the two replaceable callbacks.
constinit InterpreterMemoryCallbacks::Resize* volatile
    InterpreterMemoryCallbacks::resizeCallback = nullptr;
constinit InterpreterMemoryCallbacks::Release* volatile
    InterpreterMemoryCallbacks::releaseCallback = nullptr;

void NFS_THISCALL Release_61d6d0(void*, void*, unsigned);
void* NFS_THISCALL Reallocate_61d780(void*, void*, void*, unsigned, unsigned, unsigned);

InterpreterMemoryCallbacks::Resize* InterpreterMemoryCallbacks::Replace(
        Resize* resize, Release* release) {
    // Native holds both incoming words before it publishes either callback.
    asm volatile("" : "+r"(resize), "+r"(release) : : "memory");
    ResizeSlot() = resize;
    ReleaseSlot() = release;
    return resize;
}

unsigned InterpreterMemoryCallbacks::ReleaseKeepingResult(ValueStack*, void*, unsigned, int) {
    asm volatile("jmp *" NFS_LUA_RELEASE_SLOT_ASM : : : "memory");
}

void* InterpreterMemoryCallbacks::ResizeDefault(ValueStack*, void*, unsigned, unsigned, int) {
    // Native 61E520 interleaves argument reads and pushes. Fetch the live
    // runtime only once the five outgoing words have been written.
    asm volatile(
        "movl 20(%%esp),%%eax\n\t"
        "movl 16(%%esp),%%ecx\n\t"
        "movl 12(%%esp),%%edx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl 12(%%esp),%%eax\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl 12(%%esp),%%ecx\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl " NFS_ASM_AT(luaRuntimePublication, +0x0, 0x0091e0c8) ",%%ecx\n\t"
        "call %c0\n\t.cfi_adjust_cfa_offset -20\n\tret"
        : : "i"(&Reallocate_61d780) : "memory");
}

void InterpreterMemoryCallbacks::ReleaseDefault(ValueStack*, void*, unsigned, int) {
    // Native 61E550 does not load the runtime for a null block and leaves
    // EAX as set by that test path or by the runtime release entry.
    asm volatile(
        "movl 8(%%esp),%%eax\n\t"
        "testl %%eax,%%eax\n\t"
        "jz 1f\n\t"
        "movl 12(%%esp),%%ecx\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl " NFS_ASM_AT(luaRuntimePublication, +0x0, 0x0091e0c8) ",%%ecx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t.cfi_adjust_cfa_offset -8\n\t"
        "1: ret"
        : : "i"(&Release_61d6d0) : "memory", "cc");
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x006073b0, nfs::lua::InterpreterMemoryCallbacks::Replace);
NFS_DIAGNOSTIC_CODE(0x006073b0, nfs::lua::InterpreterMemoryCallbacks::Replace);
NFS_BIND_CODE(0x0061e520, nfs::lua::InterpreterMemoryCallbacks::ResizeDefault);
NFS_DIAGNOSTIC_CODE(0x0061e520, nfs::lua::InterpreterMemoryCallbacks::ResizeDefault);
NFS_BIND_CODE(0x0061e550, nfs::lua::InterpreterMemoryCallbacks::ReleaseDefault);
NFS_DIAGNOSTIC_CODE(0x0061e550, nfs::lua::InterpreterMemoryCallbacks::ReleaseDefault);
