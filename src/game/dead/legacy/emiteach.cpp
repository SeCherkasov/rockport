#include "game/string/byte_string.h"
#include "core/hook.h"

namespace nfs::dead {

// 0x007D3E60, 79 bytes, cdecl, variadic: (sink, count, ...). Hands each of the
// count words that follow to 0x007D0BE0 together with the sink.
//
// The original walks its own incoming frame -- `lea eax,[ebp+0x10]` at
// 0x007D3E66 is the va_start, and the cursor is advanced by four before the
// word is read back from behind it -- so the count is the only thing that stops
// the walk. ComposeLocales (0x007D3B60) passes three strings; 0x007D4020
// passes two at each of its two call sites.
void EmitEach_7d3e60(void* sink, int count, ...) {
    __builtin_va_list rest;
    __builtin_va_start(rest, count);
    for (int index = 0; index < count; ++index) {
        void* const value = __builtin_va_arg(rest, void*);
        ::nfs::str::bytes::Append(
            static_cast<char*>(sink), static_cast<const char*>(value));
    }
    __builtin_va_end(rest);
}
}  // namespace nfs::dead

NFS_BIND_CODE(0x007d3e60, nfs::dead::EmitEach_7d3e60);
NFS_DIAGNOSTIC_CODE(0x007d3e60, nfs::dead::EmitEach_7d3e60);
