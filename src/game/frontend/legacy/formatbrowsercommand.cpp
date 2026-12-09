#include "core/hook.h"
#include "game/string/formatting/formatter.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/online/browser_command.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend::browser_command_detail {
alignas(32) constinit BrowserCommandStorage browserCommand{};
}  // namespace nfs::frontend::browser_command_detail

// FormatBrowserCommand, zFe.obj.


namespace nfs::sweep18 {
namespace {


int FormatBrowserCommand(char* buffer, const char* format, ...) {
    __builtin_va_list arguments;
    __builtin_va_start(arguments, format);
    constexpr int room = ::nfs::frontend::kBrowserCommandCapacity - 1;
    const int written = ::nfs::str::format::PrintfFormatter::FormatBounded(
        buffer, room, format, arguments);
    buffer[room] = '\0';
    __builtin_va_end(arguments);
    return written;
}

}  // namespace

// 0x0053A340. Build the browser command string. The url argument falls back
// to the literal at 0x0089DEB8 -- copied onto the stack twelve bytes and a
// half at a time, exactly as the original does -- when it is empty, and the
// whole thing is skipped when the format plus its 0x24 bytes of slack would
// not fit in 0x200. The two loops measure strings and are written through the
// usual barrier: at -O3 GCC turns either of them into a call to the C
// library's strlen, and the module is linked without one.
__attribute__((optimize("no-tree-loop-distribute-patterns",
                        "no-optimize-strlen")))
void FormatBrowserCommand_53a340(const char* url, unsigned first,
                                 unsigned second, unsigned third,
                                 unsigned fourth) {
    struct Fallback {
        unsigned first;
        unsigned second;
        unsigned third;
        unsigned short tail;
    } fallback;
    const char* text = url;
    const char* walk = url;
    while (*walk != '\0') {
        ++walk;
    }
    if (walk == url) {
        fallback.first = *reinterpret_cast<const unsigned*>(NFS_AT(rdata_0089DEB8));
        fallback.second = *reinterpret_cast<const unsigned*>(NFS_AT(rdata_0089DEB8, 0x4));
        fallback.third = *reinterpret_cast<const unsigned*>(NFS_AT(rdata_0089DEB8, 0x8));
        fallback.tail = *reinterpret_cast<const unsigned short*>(NFS_AT(rdata_0089DEB8, 0xc));
        text = reinterpret_cast<const char*>(&fallback);
    }
    const char* const format = reinterpret_cast<const char*>(NFS_AT(rdata_0089DE18));
    const char* end = format;
    while (*end != '\0') {
        ++end;
    }
    if (static_cast<int>(end - format) + 0x24 >= ::nfs::frontend::kBrowserCommandCapacity) {
        return;
    }
    FormatBrowserCommand(::nfs::frontend::BrowserCommandBuffer(),
                         format, 0x1e, first, text, second, third, fourth, -1);
}

}  // namespace nfs::sweep18

NFS_BIND_CODE(0x0053a340, nfs::sweep18::FormatBrowserCommand_53a340);
NFS_DIAGNOSTIC_CODE(0x0053a340, nfs::sweep18::FormatBrowserCommand_53a340);
