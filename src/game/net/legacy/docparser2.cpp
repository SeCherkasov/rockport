#include "game/net/legacy/documentparserprefix.h"
#include "game/net/sessions/document_parser_transitions.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"




// Belongs next to net/docparser.cpp: unwinding the parser's element stack.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00835C10, 32 bytes. The current top arrives in eax, the parser in esi
// and the element sought in edi. Unless the top already is the element,
// pops (0x00835D00 with 0x1000 and 1, cdecl, three words) until the entry
// at +0x18 indexed by the depth at +0x58 is the element. cdecl, bare
// `ret`; no caller in the image.

void UnwindBody_835c10(void* top, unsigned char* parser, void* element) {
    if (top == element) {
        return;
    }
    do {
        DocumentParserRuntimePrefix::AdjustStack(
            reinterpret_cast<DocumentParserRuntimePrefix*>(parser), 0x1000, 1);
    } while (At<void*>(parser, At<int>(parser, 0x58) * 4 + 0x18) != element);
}

NFS_TAKE_EAX_ESI_EDI_CDECL_R(0, void, Unwind_835c10,
                             ([[maybe_unused]] void* top,
                              [[maybe_unused]] unsigned char* parser,
                              [[maybe_unused]] void* element),
                             UnwindBody_835c10)

// 0x00835A60, 36 bytes. The state arrives in edx and the code in esi.
// Answers 1 when the row of three signed bytes the state owns in the table
// at 0x008C623C (`lea edx,[edx+edx*2+0x8c623c]`) lists the code, else 0 --
// the test DocumentParserRuntimePrefix::Accept writes inline. The base goes
// through a barrier so -O3 does not fold base+1 and base+2 into addresses
// the original never names. cdecl, bare `ret`, answer in al (the rest of
// eax is the caller's). No caller in the image.
unsigned char ListsBody_835a60(int state, int code) {
    const signed char* const row =
        ::nfs::OpaqueAt<const signed char>(reinterpret_cast<unsigned>(DocumentParserTransitions())) + state * 3;
    for (int index = 0; index < 3; ++index) {
        if (row[index] == code) {
            return 1;
        }
    }
    return 0;
}

NFS_TAKE_EDX_ESI_CDECL_R(0, unsigned char, Lists_835a60,
                         ([[maybe_unused]] int state,
                          [[maybe_unused]] int code),
                         ListsBody_835a60)

}  // namespace nfs::net

NFS_BIND_CODE(0x00835a60, nfs::net::Lists_835a60);
NFS_DIAGNOSTIC_CODE(0x00835a60, nfs::net::Lists_835a60);
NFS_BIND_CODE(0x00835c10, nfs::net::Unwind_835c10);
NFS_DIAGNOSTIC_CODE(0x00835c10, nfs::net::Unwind_835c10);
