#include "core/original_data/shared/text_tokens.h"
#include "game/string/debug_output_state.h"
#include "platform/threads.h"
#include "game/string/formatting/formatter.h"
#include <stdarg.h>
#include "core/hash.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/string/string.h"
#include "core/original_data/shared/objects.h"
#include "game/string/original_data/objects.h"



// ReportDebugText, zBWare.obj.

namespace nfs::string {

constinit DebugOutputState debugOutputState{};

unsigned SetDebugTextHandlerAddress(unsigned handler) {
    DebugOutput().handlerAddress = handler;
    return handler;
}

// 0x0045CC70, cdecl, two arguments (a zero-extended level byte and a
// message), bare ret. The level is sign-extended only for the handler call.
// Silent unless the process-wide switch at 0x0090E630 is set. If a
// handler is registered at 0x0090E634 and the reentrancy guard byte at
// 0x0090E638 is clear, it is given first refusal (guard set for the
// duration of the call); if it answers non-zero, nothing else happens. In
// every other case -- no handler, guard already held, or the handler
// declined -- the text goes through the variadic sink at 0x007C5E60 with
// the fixed format at 0x008941F8 and then out of the process.
//
// 0x00890190 is not a function of the game's: it is the import slot for
// KERNEL32!OutputDebugStringA, and the call is `call ds:0x890190` with the
// message already pushed. That makes this a debug-print relay and not an
// allocator, and it makes the call __stdcall -- there is no `add esp,0x4`
// behind it.
void ReportDebugText_45cc70(unsigned level, void* text) {
    auto& output = DebugOutput();
    if (output.enabled == 0u) {
        return;
    }

    using Handler = unsigned char(signed char, void*);
    Handler* const handler = reinterpret_cast<Handler*>(output.handlerAddress);
    bool handled = false;
    if (handler != nullptr && output.inHandler == 0) {
        output.inHandler = 1;
        const signed char signedLevel = __builtin_bit_cast(
            signed char, static_cast<unsigned char>(level));
        handled = handler(signedLevel, text) != 0;
        output.inHandler = 0;
    }

    if (!handled) {
        ::nfs::str::format::PrintfFormatter::PrintStandard(
            reinterpret_cast<const char*>(NFS_AT(singleStringFormat)), text);
        ::nfs::platform::WriteDebuggerText(static_cast<const char*>(text));
    }
}

}  // namespace nfs::string

NFS_BIND_CODE(0x0045cc70, nfs::string::ReportDebugText_45cc70);
NFS_DIAGNOSTIC_CODE(0x0045cc70, nfs::string::ReportDebugText_45cc70);

NFS_BIND_CODE(0x0045cc20, nfs::string::SetDebugTextHandlerAddress);
NFS_DIAGNOSTIC_CODE(0x0045cc20, nfs::string::SetDebugTextHandlerAddress);
