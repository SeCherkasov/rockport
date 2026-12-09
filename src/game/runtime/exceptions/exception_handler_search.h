#pragma once
#include <cstddef>

namespace nfs::runtime {

// These are borrowed native argument homes, not a snapshot. Rethrow replaces
// exception/context in place; callbacks may change words used by later stages.
struct __attribute__((may_alias)) CatchSearchArguments {
    void* exception;
    void* registration;
    void* context;
    void* dispatcher;
    void* info;
    unsigned char recursive;
    unsigned char unk_15[3];
    int depth;
    void* marker;
};
struct __attribute__((may_alias)) ForeignSearchArguments {
    void* exception;
    void* registration;
    void* context;
    void* dispatcher;
    void* info;
    int state;
    int depth;
    void* marker;
};
static_assert(sizeof(CatchSearchArguments) == 32);
static_assert(offsetof(CatchSearchArguments, context) == 8);
static_assert(offsetof(CatchSearchArguments, recursive) == 20);
static_assert(offsetof(CatchSearchArguments, marker) == 28);
static_assert(sizeof(ForeignSearchArguments) == 32);
static_assert(offsetof(ForeignSearchArguments, state) == 20);
static_assert(offsetof(ForeignSearchArguments, depth) == 24);

class ExceptionHandlerSearch {
public:
    static void Search(void* exception, void* registration, void* context,
                       void* dispatcher, void* info, unsigned char recursive,
                       int depth, void* marker);
    static void SearchForeign(void* exception, void* registration, void* context,
                              void* dispatcher, void* info, int state,
                              int depth, void* marker);
    static void SearchIncoming(volatile CatchSearchArguments* input);
    static void SearchForeignIncoming(volatile ForeignSearchArguments* input);

private:
    static bool NormalizeRethrow(volatile CatchSearchArguments& input,
                                 unsigned char& rethrow);
    static void SearchCpp(volatile CatchSearchArguments& input, int state,
                          unsigned char rethrow);
    static void DispatchForeign(volatile CatchSearchArguments& input, int state);
};
}  // namespace nfs::runtime
