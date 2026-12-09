#include "game/memory/formatting/game_format.h"
#include "game/time/counter_calibration.h"
#include <cstddef>
#include <cstdint>
#include <stdarg.h>

#include "game/memory/formatting/game_text_formatter.h"
#include "game/frontend/language/package_text.h"
#include "game/runtime/integer_shifts.h"
#include "platform/clock.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/string/string.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
long double SecondsSinceReading(unsigned reading);
}  // namespace nfs::frontend

// Three formatting entries use the string-owned VSPrintf body at 0x004643D0.
// It retains native call/time accounting; the formatting itself remains two
// levels below that entry.
//
// They are transcribed rather than skipped because between them they carry
// three hundred call sites, and because two of the three are not what their
// shape suggests.
//
// A forwarder like this is written with `...` and va_start rather than by
// taking the address of the last named argument by hand. On this target the
// two are the same address; va_start is the one that stays right if the
// compiler ever decides to keep an argument in a register.

namespace nfs::str {

// The plain one.
int Format(char* destination, const char* format, ...) {
    va_list arguments;
    va_start(arguments, format);
    const int written = VSPrintf(destination, format, static_cast<void*>(arguments));
    va_end(arguments);
    return written;
}

// The second argument looks like the size of the destination and is never
// read: the original loads its arguments from [esp+4] and [esp+0xc] and steps
// straight over [esp+8]. Callers pass a bound that does not bound anything.
// It is kept in the signature because dropping it would change how much the
// caller leaves on the stack, which is the one thing that must not change.
int FormatIgnoringSize(char* destination, int /*size*/, const char* format,
                       ...) {
    va_list arguments;
    va_start(arguments, format);
    const int written = VSPrintf(destination, format, static_cast<void*>(arguments));
    va_end(arguments);
    return written;
}

// Formats into 256 bytes of its own stack and hashes the result. Nothing
// bounds the write: a format that expands past the buffer runs off the frame
// in the original exactly as it does here.
unsigned HashFormatted(const char* format, ...) {
    char text[0x100];

    va_list arguments;
    va_start(arguments, format);
    VSPrintf(text, format, static_cast<void*>(arguments));
    va_end(arguments);

    return Hash(text);
}

}  // namespace nfs::str

namespace nfs::str {

namespace {

::nfs::memory::GameFormatStatistics& Timing() {
    return ::nfs::memory::GameFormattingStatistics();
}

}  // namespace

// Original 0x004643D0, 125 bytes. bVSPrintf(buffer, format, arguments):
// QPC -> _allshr(raw EDX:EAX, 0x90E63C) -> GameTextFormatter -> wide ticker
// difference -> one float rounding into 0x90E658 -> increment 0x90E65C.
// The raw QPC words and x87 return/store sequence preserve the original ABI
// and floating-point behavior. The sink limit special-case is retained for
// the physical shared FE buffer at 0x0091C5C0.
using Print4643d0TickFn = long double(unsigned start);

int VSPrintf(char* buffer, const char* format, void* arguments) {
    unsigned counter[2];
    ::nfs::platform::QueryPerformanceCounter(counter);
    // Preserve the original raw reads, including their uninitialized values
    // if the QPC import leaves either output word untouched.
    unsigned rawLow;
    unsigned rawHigh;
    asm volatile("movl %[low], %[rawLow]\n\t"
                 "movl %[high], %[rawHigh]"
                 : [rawLow] "=&r"(rawLow), [rawHigh] "=&r"(rawHigh)
                 : [low] "m"(counter[0]), [high] "m"(counter[1])
                 : "memory");
    const unsigned start = static_cast<unsigned>(
        ::nfs::runtime::ShiftRightSigned64(
            rawLow, __builtin_bit_cast(int, rawHigh), ::nfs::time::TickerShift()));
    unsigned sink[4];
    sink[0] = reinterpret_cast<unsigned>(buffer);
    sink[1] = buffer == ::nfs::frontend::PackageTextBuffer()
                  ? ::nfs::frontend::kPackageTextCapacity
                  : 0x7fffffffu;
    reinterpret_cast<unsigned char*>(sink)[8] = 0;
    sink[3] = 0u;
    const int written = ::nfs::memory::GameTextFormatter::Format(
        sink, format, static_cast<char*>(arguments));
    const long double elapsed =
        ::nfs::Named<Print4643d0TickFn>(&::nfs::frontend::SecondsSinceReading)(start);
    auto& timing = Timing();
    unsigned publishedCount;
    asm volatile("fadds %[total]\n\t"
                 "movl %[calls], %%eax\n\t"
                 "incl %%eax\n\t"
                 "fstps %[total]\n\t"
                 "movl %%eax, %[calls]"
                 : "=&a"(publishedCount), [total] "+m"(timing.elapsed),
                   [calls] "+m"(timing.calls)
                 : "t"(elapsed)
                 : "cc", "memory", "st");
    return written;
}

}  // namespace nfs::str

NFS_BIND_CODE(0x004647c0, nfs::str::Format);
NFS_DIAGNOSTIC_CODE(0x004647c0, nfs::str::Format);
NFS_BIND_CODE(0x004643d0, nfs::str::VSPrintf);
NFS_DIAGNOSTIC_CODE(0x004643d0, nfs::str::VSPrintf);
NFS_BIND_CODE(0x00515e20, nfs::str::FormatIgnoringSize);
NFS_DIAGNOSTIC_CODE(0x00515e20, nfs::str::FormatIgnoringSize);
NFS_BIND_CODE(0x00573140, nfs::str::HashFormatted);
NFS_DIAGNOSTIC_CODE(0x00573140, nfs::str::HashFormatted);
