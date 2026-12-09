#pragma once

namespace nfs::text {

// The formatter's native callers retain these outputs across the lookup call.
struct __attribute__((may_alias)) LocalizedTextRegisters {
    unsigned eax, ecx, edx;
};
static_assert(sizeof(LocalizedTextRegisters) == 12);
static_assert(__builtin_offsetof(LocalizedTextRegisters, ecx) == 4);
static_assert(__builtin_offsetof(LocalizedTextRegisters, edx) == 8);

class LocalizedTextFormatter {
public:
    // A key without substitutions, including the native copied-argument pops.
    static void FormatKey(LocalizedTextRegisters* registers);
    static void* SetLookupCallback(void* callback);
    static void* FormatWithText(int key, const char* specification, const void* text);

    // The compatibility entry supplies its actual argument cells and scratch.
    static void FormatBorrowed(volatile unsigned* arguments, void* scratch,
                               LocalizedTextRegisters* registers);
};

}  // namespace nfs::text
