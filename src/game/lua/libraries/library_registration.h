#pragma once

#include <cstddef>

namespace nfs::lua {
struct ValueStack;

struct __attribute__((may_alias)) LibraryFunction {
    const char* name;
    int (*callback)(void* state);
};
static_assert(sizeof(LibraryFunction) == 8);
static_assert(offsetof(LibraryFunction, callback) == 4);

// Publishes a named library and closes each registered function over the
// existing stack upvalues. The entry borrows and updates its original cells.
class LibraryRegistration final {
public:
    // The native register entry and ordinary caller share two late input cells.
    static void __attribute__((naked, noipa)) RegisterFunction(
        ValueStack* state, const char* nameSpace, const char* name, void* function);
    static void __attribute__((naked, noipa)) RegisterFunctionEntry();
    static ValueStack* __attribute__((naked, noipa)) Open(
        ValueStack* state, const char* name, const LibraryFunction* functions,
        int upvalues);
private:
    static void RegisterFunctionIncoming(
        ValueStack* state, const char* nameSpace, volatile unsigned* cells);
    static ValueStack* OpenIncoming(volatile unsigned* arguments);
};
}  // namespace nfs::lua
