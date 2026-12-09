#include "game/runtime/thread_exception_handlers.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"
#include <cstddef>

namespace nfs::runtime {
namespace {
using Filter = int __attribute__((stdcall))(void*);
typedef void* PointerCell __attribute__((may_alias));
typedef Filter* FilterCell __attribute__((may_alias));

// Only the observed EXCEPTION_RECORD prefix participates in this policy.
struct __attribute__((may_alias)) CppExceptionPrefix {
    unsigned code;
    unsigned char unk_04[0x0c];
    unsigned parameterCount;
    unsigned magic;
};
static_assert(offsetof(CppExceptionPrefix, parameterCount) == 0x10);
static_assert(offsetof(CppExceptionPrefix, magic) == 0x14);
static_assert(sizeof(CppExceptionPrefix) == 0x18);

volatile CppExceptionPrefix* CurrentRecord(void* const volatile* arguments) {
    PointerCell const volatile* const pointers =
        static_cast<PointerCell const volatile*>(*arguments);
    return static_cast<volatile CppExceptionPrefix*>(*pointers);
}

Filter* PreviousFilter() {
    return *reinterpret_cast<FilterCell const volatile*>(NFS_AT(bss_009BAC18));
}
}  // namespace

int ThreadExceptionHandlers::ForwardUnhandledIncoming(
    void* const volatile* arguments) {
    // Each native condition obtains the pointer and record again, including
    // the second magic comparison; do not snapshot the exception packet.
    if (CurrentRecord(arguments)->code == 0xe06d7363u &&
        CurrentRecord(arguments)->parameterCount == 3u &&
        (CurrentRecord(arguments)->magic == 0x19930520u ||
         CurrentRecord(arguments)->magic == 0x19930521u)) {
        Terminate();
    }

    if (PreviousFilter() != nullptr &&
        ThreadExceptionHandlers::IsValidCodePointer(
            reinterpret_cast<void*>(PreviousFilter())) != 0) {
        // Validation may replace both the public argument and the saved
        // handler. Read the argument first, then the final callback target.
        void* const pointers = *arguments;
        Filter* const filter = PreviousFilter();
        return filter(pointers);
    }
    return 0;
}

int __attribute__((stdcall)) ThreadExceptionHandlers::ForwardUnhandled(void*) {
    // Borrow the original public S4 cell without reproducing native EBP homes.
    asm volatile("leal 4(%%esp), %%eax\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\t"
                 "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "ret $4"
                 : : "i"(&ForwardUnhandledIncoming)
                 : "eax", "ecx", "edx", "memory", "cc");
}

}  // namespace nfs::runtime

NFS_DIAGNOSTIC_CODE(0x007d0b20, nfs::runtime::ThreadExceptionHandlers::ForwardUnhandled);
