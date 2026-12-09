#include "game/memory/formatting/release_printf.h"

#include "game/memory/formatting/game_text_formatter.h"
#include "game/string/debug_output_state.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// ReleasePrintf, zBWare.obj.

namespace nfs::memory {
// 0x00464780, 62 bytes. bReleasePrintf: nothing (0) while the switch at
// 0x0090E630 is clear; otherwise the formatter 0x00462A80 (cdecl, sink,
// format, va_list) gets a 16-byte local sink whose words +0x0, +0x4,
// +0xC are zero and byte +0x8 is 1 (0x004647AD); its answer is returned.
// Cdecl, variadic, bare `ret`.
int ReleasePrintf(const char* format, ...) {
    if (::nfs::string::DebugOutput().enabled == 0u) {
        return 0;
    }
    unsigned sink[4];
    sink[0] = 0u;
    sink[1] = 0u;
    sink[3] = 0u;
    reinterpret_cast<unsigned char*>(sink)[8] = 1u;
    __builtin_va_list args;
    __builtin_va_start(args, format);
    const int answer =
        GameTextFormatter::Format(sink, format, args);
    __builtin_va_end(args);
    return answer;
}

}  // namespace nfs::memory

NFS_BIND_CODE(0x00464780, nfs::memory::ReleasePrintf);
NFS_DIAGNOSTIC_CODE(0x00464780, nfs::memory::ReleasePrintf);
