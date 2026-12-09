#include <cstdarg>
#include "game/string/formatting/formatter.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void Break_862d24();
}  // namespace nfs::frontend
namespace nfs::net {
}  // namespace nfs::net



namespace nfs::net {

// 0x00862D74, 68 bytes. Reports a failure: the message is formatted into
// the 0x800-byte buffer at 0x009C4778 (0x007DF530, vsnprintf shape) or
// emptied when the format is null, printed at level 2 as "ERROR: %s"
// (0x008C8204, 0x00862DCB), and 0x00862D24 is entered last (a tail jump
// in the original). cdecl, variadic, `ret`.
using Print862d74Fn = int(int level, const char* format, ...);
using Break862d74Fn = void();

void Fail_862d74(const char* format, ...) {
    constexpr unsigned kBufferSize = 0x800u;
    alignas(8) static constinit char failureBuffer[kBufferSize]{};
    char* const buffer = failureBuffer;
    if (format != nullptr) {
        va_list args;
        va_start(args, format);
        ::nfs::str::format::PrintfFormatter::FormatBounded(buffer, kBufferSize, format, args);
        va_end(args);
    } else {
        buffer[0] = 0;
    }
    ::nfs::CodeAt<Print862d74Fn>(0x00862dcbu)(
        2, reinterpret_cast<const char*>(NFS_AT(rdata_008C8204)), buffer);
    ::nfs::Named<Break862d74Fn>(&::nfs::frontend::Break_862d24)();
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00862d74, nfs::net::Fail_862d74);
NFS_DIAGNOSTIC_CODE(0x00862d74, nfs::net::Fail_862d74);
