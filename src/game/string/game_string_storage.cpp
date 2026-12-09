#include "game/string/game_string.h"
#include "game/stl/original_data/low_rdata.h"
#include "game/runtime/exceptions/cxx_exception_record.h"
#include "game/memory/pools/fast_memory.h"
#include "core/fill.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "platform/native_frame_unwind.h"

namespace {
struct CopyAllocation {
    nfs::str::GameString* string;
    unsigned requested;
    unsigned wanted;
    char* fresh;
};

const char* AllocationTag() {
    return nfs::OpaqueAt<const char>(NFS_AT(stlPoolTag));
}

// MSVC's native catch dispatcher reads these records directly. Only the
// allocation has try states; copying, releasing and publishing run disarmed.
struct UnwindState { int previous; void (*action)(); };
struct CatchHandler {
    unsigned flags;
    const void* type;
    int objectOffset;
    void* (*handler)();
};
struct TryBlock {
    int low;
    int high;
    int catchHigh;
    unsigned handlerCount;
    const CatchHandler* handlers;
};
struct CopyFunctionInfo {
    unsigned magic;
    int stateCount;
    const UnwindState* states;
    unsigned tryCount;
    const TryBlock* tries;
    unsigned ipCount;
    const void* ipMap;
};
static_assert(sizeof(UnwindState) == 8);
static_assert(sizeof(CatchHandler) == 16);
static_assert(sizeof(TryBlock) == 20);
static_assert(sizeof(CopyFunctionInfo) == 28);
}

extern "C" void* nfs_game_string_copy_retry() __asm__("nfs_game_string_copy_retry");
extern "C" void* nfs_game_string_copy_failure() __asm__("nfs_game_string_copy_failure");

namespace {
// Original 0x8c94f4 / 0x8c9534: inner retry failure, then outer first failure.
const UnwindState kStates[] = {{-1, nullptr}, {-1, nullptr}, {1, nullptr}, {1, nullptr}};
const CatchHandler kFailure[] = {{0u, nullptr, 0, nfs_game_string_copy_failure}};
const CatchHandler kRetry[] = {{0u, nullptr, 0, nfs_game_string_copy_retry}};
const TryBlock kTries[] = {{2, 2, 3, 1u, kFailure}, {0, 0, 3, 1u, kRetry}};
}
extern "C" const CopyFunctionInfo nfs_game_string_copy_info
    __asm__("nfs_game_string_copy_info") = {0x19930520u, 4, kStates, 2u, kTries, 0u, nullptr};

extern "C" void nfs_game_string_copy_first(CopyAllocation*) __asm__("nfs_game_string_copy_first");
extern "C" __attribute__((used, noipa)) void nfs_game_string_copy_first(CopyAllocation* state) {
    state->fresh = static_cast<char*>(
        nfs::memory::FastMem::Global().Allocate(state->wanted + 1u, AllocationTag()));
}

extern "C" void nfs_game_string_copy_second(CopyAllocation*) __asm__("nfs_game_string_copy_second");
extern "C" __attribute__((used, noipa)) void nfs_game_string_copy_second(CopyAllocation* state) {
    const unsigned requested = state->requested;
    state->fresh = static_cast<char*>(
        nfs::memory::FastMem::Global().Allocate(requested + 1u, AllocationTag()));
    state->wanted = requested;
}

extern "C" [[noreturn]] void nfs_game_string_copy_reset(CopyAllocation*) __asm__("nfs_game_string_copy_reset");
extern "C" [[noreturn]] __attribute__((used, noipa)) void nfs_game_string_copy_reset(CopyAllocation* state) {
    state->string->Clear();
    nfs::runtime::RaiseCxxException(nullptr, nullptr);
    __asm__ volatile("int3");
    __builtin_unreachable();
}

extern "C" void nfs_game_string_copy_handler() __asm__("nfs_game_string_copy_handler");
extern "C" __attribute__((naked, used, noipa)) void nfs_game_string_copy_handler() {
    __asm__ volatile(
        "movl $nfs_game_string_copy_info,%eax\n\t"
        "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL);  // Existing __CxxFrameHandler 0x7c4cd0.
}

// Catch funclets enter with the allocation frame's EBP (registration + 0xc).
// -0x10 is the runtime's saved ESP; -0x14 holds the CopyAllocation pointer.
extern "C" __attribute__((naked, used, noipa)) void* nfs_game_string_copy_retry() {
    __asm__ volatile(
        "movl %esp,-16(%ebp)\n\t"
        "pushl %ebx\n\t"
        "movl %esp,%ebx\n\t"
        "andl $-16,%esp\n\t"
        "subl $12,%esp\n\t"
        "pushl -20(%ebp)\n\t"
        "movb $2,-4(%ebp)\n\t"
        "call nfs_game_string_copy_second\n\t"
        "movl %ebx,%esp\n\t"
        "popl %ebx\n\t"
        "movl $.Lgame_string_copy_continue,%eax\n\t"
        "ret");
}

extern "C" __attribute__((naked, used, noipa)) void* nfs_game_string_copy_failure() {
    __asm__ volatile(
        "andl $-16,%esp\n\t"
        "subl $12,%esp\n\t"
        "pushl -20(%ebp)\n\t"
        "call nfs_game_string_copy_reset\n\t"
        "int3");
}

extern "C" void nfs_game_string_copy_allocate(CopyAllocation*) __asm__("nfs_game_string_copy_allocate");
extern "C" __attribute__((naked, noipa)) void nfs_game_string_copy_allocate(CopyAllocation*) {
    __asm__ volatile(
        "pushl %ebp\n\t"
        "movl %esp,%ebp\n\t"
        "pushl $-1\n\t"
        "pushl $nfs_game_string_copy_handler\n\t"
        "movl %fs:0,%eax\n\t"
        "pushl %eax\n\t"
        "movl %esp,%fs:0\n\t"
        "subl $12,%esp\n\t"
        "pushl %ebx\n\t"
        "pushl %esi\n\t"
        "pushl %edi\n\t"
        "movl 8(%ebp),%eax\n\t"
        "movl %eax,-20(%ebp)\n\t"
        "andl $-16,%esp\n\t"
        "movl %esp,-16(%ebp)\n\t"
        "subl $12,%esp\n\t"
        "pushl %eax\n\t"
        "movl $0,-4(%ebp)\n\t"
        "call nfs_game_string_copy_first\n"
        ".Lgame_string_copy_continue:\n\t"
        "movl $-1,-4(%ebp)\n\t"
        "movl -12(%ebp),%eax\n\t"
        "movl %eax,%fs:0\n\t"
        "leal -36(%ebp),%esp\n\t"
        "popl %edi\n\t"
        "popl %esi\n\t"
        "popl %ebx\n\t"
        "leave\n\t"
        "ret");
}

namespace nfs::str {
char* GameString::CopyStorage(unsigned requested, unsigned oldLength) {
    unsigned wanted = requested | 15u;
    if (wanted > 0xfffffffeu) {
        wanted = requested;
    } else {
        const unsigned previousCapacity = capacity;
        if (wanted / 3u < previousCapacity / 2u &&
            previousCapacity <= 0xfffffffeu - previousCapacity / 2u)
            wanted = previousCapacity + previousCapacity / 2u;
    }
    CopyAllocation allocation{this, requested, wanted, nullptr};
    nfs_game_string_copy_allocate(&allocation);
    char* const fresh = allocation.fresh;
    if (oldLength != 0u) CopyBlock(fresh, Data(), oldLength);
    const unsigned previousCapacity = capacity;
    if (previousCapacity >= 16u && storage.heapText != nullptr)
        memory::FastMem::Global().Free(storage.heapText, previousCapacity + 1u, AllocationTag());
    storage.heapText = fresh;
    capacity = allocation.wanted;
    size = oldLength;
    char* const answer = allocation.wanted < 16u
        ? reinterpret_cast<char*>(&storage) : fresh;
    answer[oldLength] = '\0';
    return answer;
}
}  // namespace nfs::str
