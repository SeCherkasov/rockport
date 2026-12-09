#pragma once
#include <cstddef>

namespace nfs::runtime {
// These remain the four original caller homes, including callback mutations.
struct __attribute__((may_alias)) CatchObjectArguments {
    void* exception;
    void* registration;
    void* handler;
    void* catchable;
};
static_assert(sizeof(CatchObjectArguments) == 16);
static_assert(offsetof(CatchObjectArguments, handler) == 8);
static_assert(offsetof(CatchObjectArguments, catchable) == 12);

class ExceptionCatchObject {
public:
    static void Build(void* exception, void* registration, void* handler,
                      void* catchable);
    // Called by the native EH boundary before and after its scope is armed.
    static int PrepareIncoming(volatile CatchObjectArguments* input,
                               void** destination);
    static void CopyIncoming(volatile CatchObjectArguments* input,
                             void* destination);
    static void TerminateCopyFault();

private:
    static bool CheckStorage(volatile CatchObjectArguments& input,
                             void* destination);
    static void CopyReference(volatile CatchObjectArguments& input,
                              void* destination);
    static void CopySimple(volatile CatchObjectArguments& input,
                           void* destination);
    static void CopyAdjusted(volatile CatchObjectArguments& input,
                             void* destination);
    static void CopyConstructed(volatile CatchObjectArguments& input,
                                void* destination);
};
}  // namespace nfs::runtime
