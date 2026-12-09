#include "game/runtime/diagnostics/diagnostic_report.h"
#include "game/string/formatting/formatter.h"
#include "core/hook.h"
#include "game/file/streams/static_streams.h"
#include <limits>

namespace nfs::str::format {
namespace {
constexpr int Unbounded = std::numeric_limits<int>::max();
constexpr char FormatRequired[] = "format != NULL";
constexpr char StreamRequired[] = "str != NULL";
constexpr char BufferRequired[] = "string != NULL";
constexpr char BoundedPrintSource[] = R"(f:\vs70builds\3077\vc\crtbld\crt\src\sprintf.c)";
constexpr char BoundedFormatSource[] = R"(f:\vs70builds\3077\vc\crtbld\crt\src\vsprintf.c)";

void AssertPointer(const void* pointer, const char* source, int line, const char* message) {
    if (!pointer && runtime::DiagnosticReport::Report(2, source, line, nullptr, message) == 1)
        __asm__ volatile("int3");
}
}
int PrintfFormatter::PrintStandard(const char* format, ...) {
    __builtin_va_list arguments;
    __builtin_va_start(arguments, format);
    AssertPointer(format, "printf.c", 0x36, FormatRequired);
    const int result = ToStream(file::StandardOutputStream(), format, arguments, 1);
    __builtin_va_end(arguments);
    return result;
}
int PrintfFormatter::PrintStream(file::Stream* stream, const char* format, ...) {
    __builtin_va_list arguments;
    __builtin_va_start(arguments, format);
    AssertPointer(stream, "fprintf.c", 0x38, StreamRequired);
    AssertPointer(format, "fprintf.c", 0x39, FormatRequired);
    const int result = ToStream(stream, format, arguments);
    __builtin_va_end(arguments);
    return result;
}
int PrintfFormatter::FormatStream(file::Stream* stream, const char* format, __builtin_va_list arguments) {
    AssertPointer(stream, "vfprintf.c", 0x35, StreamRequired);
    AssertPointer(format, "vfprintf.c", 0x36, FormatRequired);
    return ToStream(stream, format, arguments);
}
int PrintfFormatter::FormatStandard(const char* format, char* arguments) {
    AssertPointer(format, "vprintf.c", 0x31, FormatRequired);
    return ToStream(file::StandardOutputStream(), format, arguments);
}
int PrintfFormatter::PrintBounded(char* buffer, int room, const char* format, ...) {
    __builtin_va_list arguments;
    __builtin_va_start(arguments, format);
    AssertPointer(format, BoundedPrintSource, 0x5d, FormatRequired);
    AssertPointer(buffer, BoundedPrintSource, 0x5e, BufferRequired);
    const int result = ToBuffer(buffer, room, format, arguments);
    __builtin_va_end(arguments);
    return result;
}
int PrintfFormatter::FormatBounded(char* buffer, int room, const char* format, __builtin_va_list arguments) {
    AssertPointer(format, BoundedFormatSource, 0x5a, FormatRequired);
    return ToBuffer(buffer, room, format, arguments);
}
int PrintfFormatter::PrintBuffer(char* buffer, const char* format, ...) {
    __builtin_va_list arguments;
    __builtin_va_start(arguments, format);
    AssertPointer(format, "sprintf.c", 0x5d, FormatRequired);
    AssertPointer(buffer, "sprintf.c", 0x5e, BufferRequired);
    const int result = ToBuffer(buffer, Unbounded, format, arguments);
    __builtin_va_end(arguments);
    return result;
}
int PrintfFormatter::FormatBuffer(char* buffer, const char* format, char* arguments) {
    AssertPointer(format, "vsprintf.c", 0x5a, FormatRequired);
    AssertPointer(buffer, "vsprintf.c", 0x5d, BufferRequired);
    return ToBuffer(buffer, Unbounded, format, arguments);
}

}  // namespace nfs::str::format

NFS_BIND_CODE(0x007c5e60, nfs::str::format::PrintfFormatter::PrintStandard);
NFS_DIAGNOSTIC_CODE(0x007c5e60, nfs::str::format::PrintfFormatter::PrintStandard);
NFS_BIND_CODE(0x007cb290, nfs::str::format::PrintfFormatter::PrintStream);
NFS_DIAGNOSTIC_CODE(0x007cb290, nfs::str::format::PrintfFormatter::PrintStream);
NFS_BIND_CODE(0x007c9140, nfs::str::format::PrintfFormatter::FormatStream);
NFS_DIAGNOSTIC_CODE(0x007c9140, nfs::str::format::PrintfFormatter::FormatStream);
NFS_BIND_CODE(0x0085eb90, nfs::str::format::PrintfFormatter::FormatStandard);
NFS_DIAGNOSTIC_CODE(0x0085eb90, nfs::str::format::PrintfFormatter::FormatStandard);
NFS_BIND_CODE(0x007df440, nfs::str::format::PrintfFormatter::PrintBounded);
NFS_DIAGNOSTIC_CODE(0x007df440, nfs::str::format::PrintfFormatter::PrintBounded);
NFS_BIND_CODE(0x007df530, nfs::str::format::PrintfFormatter::FormatBounded);
NFS_DIAGNOSTIC_CODE(0x007df530, nfs::str::format::PrintfFormatter::FormatBounded);
NFS_BIND_CODE(0x007c6100, nfs::str::format::PrintfFormatter::PrintBuffer);
NFS_DIAGNOSTIC_CODE(0x007c6100, nfs::str::format::PrintfFormatter::PrintBuffer);
NFS_BIND_CODE(0x007c9b40, nfs::str::format::PrintfFormatter::FormatBuffer);
NFS_DIAGNOSTIC_CODE(0x007c9b40, nfs::str::format::PrintfFormatter::FormatBuffer);
