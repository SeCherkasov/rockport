#include "core/field.h"
#include "game/string/formatting/formatter.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/init/original_data/objects.h"



// The short assertion line, beside AssertAt (dead/assertat.cpp), which
// feeds the same installed reporter.

namespace nfs::init {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

}  // namespace

// 0x007C6100, sprintf: cdecl, variadic.
// The word at 0x0091DD84: the installed reporter or null, cdecl, one word.
using Reporter5cb850Fn = void(const char* line);

// 0x005CB850, 59 bytes. "ASSERT  -- %s(%d)\n" (0x008A3414) with the file
// and line is printed into a 0x200-byte buffer on the stack and handed to
// the reporter at 0x0091DD84 when one is installed. cdecl, two stack
// words, `ret`.
void AssertLine_5cb850(const char* file, int line) {
    char text[0x200];
    ::nfs::str::format::PrintfFormatter::PrintBuffer(text, Text(NFS_AT(rdata_008A3414)), file,
                                              line);
    Reporter5cb850Fn* const reporter =
        Global<Reporter5cb850Fn*>(NFS_AT(bss_0091DD84));
    if (reporter != nullptr) {
        reporter(text);
    }
}

}  // namespace nfs::init

NFS_BIND_CODE(0x005cb850, nfs::init::AssertLine_5cb850);
NFS_DIAGNOSTIC_CODE(0x005cb850, nfs::init::AssertLine_5cb850);
