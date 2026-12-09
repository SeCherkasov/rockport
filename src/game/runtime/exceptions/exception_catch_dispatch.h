#pragma once
#include <cstddef>

#define NFS_SELECT_CXX_RETHROW_STATE_SYMBOL "nfs_select_cxx_rethrow_state"

namespace nfs::runtime {

// Original eleven caller homes. The final rethrow byte is not consumed by
// dispatch; callbacks may replace any of the homes used by later stages.
struct __attribute__((may_alias)) CatchDispatchArguments {
    void* exception;
    void* registration;
    void* context;
    void* dispatcher;
    void* info;
    void* clause;
    void* type;
    void* entry;
    int depth;
    void* marker;
    unsigned char rethrow;
    unsigned char unk_29[3];
};
static_assert(sizeof(CatchDispatchArguments) == 44);
static_assert(offsetof(CatchDispatchArguments, registration) == 4);
static_assert(offsetof(CatchDispatchArguments, type) == 24);
static_assert(offsetof(CatchDispatchArguments, entry) == 28);
static_assert(offsetof(CatchDispatchArguments, marker) == 36);
static_assert(offsetof(CatchDispatchArguments, rethrow) == 40);

class ExceptionCatchDispatch {
public:
    static void Dispatch(void* exception, void* registration, void* context,
                         void* dispatcher, void* info, void* clause, void* type,
                         void* entry, int depth, void* marker,
                         unsigned char rethrow);
    static void DispatchIncoming(volatile CatchDispatchArguments* input);
    // The native rethrow handler supplies the original four EBP scratch words.
    static void SelectRethrowState(const void* info, const void* registration,
                                   void* scratch)
        __asm__(NFS_SELECT_CXX_RETHROW_STATE_SYMBOL);

private:
    static void BuildObject(volatile CatchDispatchArguments& input,
                            void* establisher);
    static void UnwindNested(volatile CatchDispatchArguments& input);
    static void AdvanceFrameState(volatile CatchDispatchArguments& input,
                                  void* establisher);
    static void* InvokeHandler(volatile CatchDispatchArguments& input,
                               void* establisher);
};
}  // namespace nfs::runtime
