#pragma once
#include <cstddef>

namespace nfs::runtime {
// Borrow the real caller cells: lock/allocation callbacks can change either.
struct __attribute__((may_alias)) ReportHookArguments {
    int mode;
    void* hook;
};
static_assert(sizeof(ReportHookArguments) == 8);
static_assert(offsetof(ReportHookArguments, hook) == 4);

class ReportHooks {
public:
    static int Set(int mode, void* hook);
    static int SetIncoming(const volatile ReportHookArguments* input);
};
}  // namespace nfs::runtime
