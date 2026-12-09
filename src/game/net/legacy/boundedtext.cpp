#include "core/hook.h"
#include "game/string/formatting/formatter.h"
#include "core/original.h"

// Bounded network formatter: empty the buffer before formatting and terminate it afterward.

namespace nfs::net {
namespace {

// 0x007DF530 -- cdecl, four stack words, plain `ret`, `add esp,0x10` at the
// call site. Not an address the module stands on. It is the band's bounded
// formatter: buffer, its size, the format and the argument list already
// started. Its answer is a real value and not a leftover -- it ends
// `mov eax,DWORD PTR [ebp-0x4]` at 0x007DF5EB -- which is why the wrapper
// below is declared with a return type rather than `void`.

}  // namespace

// ---------------------------------------------------------------------------
// 0x00846010 -- format into a buffer of a given size and terminate it.
//
// cdecl and variadic. Three named words -- ecx takes [esp+0xc] before any
// push, the third; esi takes [esp+0x8] behind one, the first; edi takes
// [esp+0x10] behind two, the second -- and then `lea eax,[esp+0x18]` at
// 0x0084601E, which behind two pushes is the address of the **fourth** word.
// That is not a read of an argument, it is `va_start`: it takes the address
// one past the last named argument and hands it to the formatter as the list.
// So the shape is (destination, size, format, ...).
//
// Two writes bracket the call and both are the original's. The buffer is
// emptied at 0x00846026, before the formatter runs, so a formatter that
// writes nothing still leaves a string; and the last byte is zeroed at
// 0x00846031 afterwards, so a formatter that filled the buffer leaves one too.
//
// The answer is the formatter's own, carried out in eax untouched by the two
// pops that follow. Declaring this `void` would have GCC leave whatever it
// liked there, which is the class of defect `make retval` was built for.
int FormatBoundedText_846010(char* destination, unsigned size,
                             const char* format, ...) {
    __builtin_va_list arguments;
    __builtin_va_start(arguments, format);

    destination[0] = '\0';
    const int written = ::nfs::str::format::PrintfFormatter::FormatBounded(
        destination, size, format, arguments);

    __builtin_va_end(arguments);
    destination[size - 1] = '\0';
    return written;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00846010, nfs::net::FormatBoundedText_846010);
NFS_DIAGNOSTIC_CODE(0x00846010, nfs::net::FormatBoundedText_846010);
