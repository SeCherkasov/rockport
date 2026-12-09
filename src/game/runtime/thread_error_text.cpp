#include "game/runtime/thread_errors.h"
#include "game/runtime/thread_record.h"
#include "game/memory/runtime_memory.h"
#include "game/string/byte_string.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"
#include <cstddef>

namespace nfs::runtime {
struct __attribute__((may_alias)) ThreadErrorTextArguments { int code; };
static_assert(sizeof(ThreadErrorTextArguments) == 4);
namespace {
constexpr const char* kThreadErrorTexts[] = {
    "No error",
    "Operation not permitted",
    "No such file or directory",
    "No such process",
    "Interrupted function call",
    "Input/output error",
    "No such device or address",
    "Arg list too long",
    "Exec format error",
    "Bad file descriptor",
    "No child processes",
    "Resource temporarily unavailable",
    "Not enough space",
    "Permission denied",
    "Bad address",
    "Unknown error",
    "Resource device",
    "File exists",
    "Improper link",
    "No such device",
    "Not a directory",
    "Is a directory",
    "Invalid argument",
    "Too many open files in system",
    "Too many open files",
    "Inappropriate I/O control operation",
    "Unknown error",
    "File too large",
    "No space left on device",
    "Invalid seek",
    "Read-only file system",
    "Too many links",
    "Broken pipe",
    "Domain error",
    "Result too large",
    "Unknown error",
    "Resource deadlock avoided",
    "Unknown error",
    "Filename too long",
    "No locks available",
    "Function not implemented",
    "Directory not empty",
    "Illegal byte sequence",
    "Unknown error",
};
constexpr int kUnknownErrorIndex =
    sizeof(kThreadErrorTexts) / sizeof(kThreadErrorTexts[0]) - 1;
static_assert(kUnknownErrorIndex == 43);

int LastErrorText() {
    return static_cast<const volatile int&>(kUnknownErrorIndex);
}

const char* ErrorMessage(int index) {
    return static_cast<const char* const volatile&>(kThreadErrorTexts[index]);
}
}
__attribute__((noipa)) char* ThreadErrors::TextIncoming(
    const volatile ThreadErrorTextArguments& input) {
    volatile ThreadRecord& thread = *ThreadRecord::Current();
    char* text;
    if (thread.errorText == nullptr) {
        thread.errorText = static_cast<char*>(::nfs::memory::runtime::Allocate(0x86u));
        if (thread.errorText == nullptr) {
            text = reinterpret_cast<char*>(NFS_AT_INT(bss_009BAA64, 4));
        } else text = thread.errorText;
    } else text = thread.errorText;

    int index;
    if (input.code < 0) index = LastErrorText();
    else {
        const int code = input.code;
        if (code >= LastErrorText()) index = LastErrorText();
        else index = input.code;
    }
    const char* const source = ErrorMessage(index);
    ::nfs::str::bytes::Copy(text, source);
    return text;
}
} // namespace nfs::runtime
