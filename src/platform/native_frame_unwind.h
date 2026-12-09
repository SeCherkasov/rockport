#pragma once

#include <cstddef>

#define NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "nfs_enter_cxx_exception_frame"
#define NFS_CALL_GUARDED_CXX_CATCH_SYMBOL "nfs_call_guarded_cxx_catch"
#define NFS_UNWIND_CXX_FRAME_TO_STATE_SYMBOL "nfs_unwind_cxx_frame_to_state"

namespace nfs::platform {
// Physical entry for tail jumps carrying FuncInfo in EAX.
int EnterCxxExceptionFrame(void* exception, void* registration, void* context,
                           void* dispatcher)
    __asm__(NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL);

void UnwindCxxFrameToState(void* registration, void* dispatcher,
                           const void* metadata, int state)
    __asm__(NFS_UNWIND_CXX_FRAME_TO_STATE_SYMBOL);

// A cleanup-only native frame keeps its registration and EBP funclets until
// the callers no longer expose physical stack cells. This is the three-word
// prefix the native unwind walker at 0x007CFC60 consumes.
struct NativeCleanupStep {
    int enclosingState;
    void (*action)();
};

struct NativeCleanupPlan {
    template<std::size_t Size>
    explicit constexpr NativeCleanupPlan(const NativeCleanupStep (&steps)[Size])
        : stateCount(static_cast<int>(Size)), states(steps) {}

    unsigned format = 0x19930520u;
    int stateCount;
    const NativeCleanupStep* states;
};

static_assert(sizeof(NativeCleanupStep) == 8);
static_assert(sizeof(NativeCleanupPlan) == 12);
static_assert(offsetof(NativeCleanupPlan, stateCount) == 4);
static_assert(offsetof(NativeCleanupPlan, states) == 8);

int HandleNativeCleanupFrame(const void* exception, void* registration,
                             void* dispatcher, const NativeCleanupPlan& plan);

// The OS supplies a native cdecl callback frame; the actual unwind may call
// C++ game code, which expects the compiler's usual stack alignment.
template<const NativeCleanupPlan& Plan>
__attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
int NativeCleanupHandler(void* exception, void* registration, void*, void* dispatcher) {
    return HandleNativeCleanupFrame(exception, registration, dispatcher, Plan);
}
}  // namespace nfs::platform
