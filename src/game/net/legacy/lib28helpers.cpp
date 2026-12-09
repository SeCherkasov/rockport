#include "core/original_data/shared/text_tokens.h"
#include "core/field.h"
#include "game/string/formatting/formatter.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"



// Bodies of EA library unit 28 that have no file of their own yet.

namespace nfs::net {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00862D36, 62 bytes. Debug print hook: a non-null format is expanded
// into the 0x800-byte buffer at 0x009C3F78 (0x007DF530, cdecl: buffer,
// size, format, va_list), a null one empties it; the buffer then goes to
// the printer stored at 0x0090D4E0 (cdecl: "%s" at 0x008941F8, text),
// whose eax is left as the answer. Cdecl, variadic, bare `ret`.
using Print862d36SinkFn = int(const char* format, const char* text);

int Print_862d36(const char* format, ...) {
    constexpr unsigned kBufferSize = 0x800u;
    alignas(8) static constinit char printBuffer[kBufferSize]{};
    char* const buffer = printBuffer;
    if (format != nullptr) {
        __builtin_va_list args;
        __builtin_va_start(args, format);
        ::nfs::str::format::PrintfFormatter::FormatBounded(buffer, kBufferSize,
                                                       format, args);
        __builtin_va_end(args);
    } else {
        buffer[0] = '\0';
    }
    return Global<Print862d36SinkFn*>(NFS_AT(data_0090D4E0))(
        reinterpret_cast<const char*>(NFS_AT(singleStringFormat)), buffer);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00862d36, nfs::net::Print_862d36);
NFS_DIAGNOSTIC_CODE(0x00862d36, nfs::net::Print_862d36);
