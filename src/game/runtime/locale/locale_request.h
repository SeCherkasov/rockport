#pragma once
#include <cstddef>

namespace nfs::runtime {
// Borrowed native arguments. Callbacks may change either original cell.
struct __attribute__((may_alias)) LocaleRequestArguments {
    int category;
    const char* wanted;
};
static_assert(sizeof(LocaleRequestArguments) == 8);
static_assert(offsetof(LocaleRequestArguments, wanted) == 4);

// The caller owns locale lock12. This worker changes category text but does
// not acquire the lock or publish a new thread-locale record.
class LocaleRequest final {
public:
    static char* ApplyLocked(int category, const char* wanted);
private:
    static char* Dispatch(const volatile LocaleRequestArguments& input, char* name);
    static char* SelectCategory(const volatile LocaleRequestArguments& input);
    static char* ApplyComposite(const char* cursor, char* name);
    static char* ApplyPlain(const volatile LocaleRequestArguments& input, char* name);
};
} // namespace nfs::runtime
