#include "game/memory/runtime_memory.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"



// Owned heap copies of text, handed in registers.

namespace nfs::frontend {
namespace {

// 0x005B66C0, 75 bytes. Replaces the heap text held in the slot at edi with
// a copy of the text at esi: the old block goes back through 0x00652B10
// (a jump to the runtime's free) and the slot is cleared; with a text, a
// block of its length plus one comes from 0x00652AD0 (a jump to malloc),
// goes into the slot, and the bytes are copied terminator included. Both
// arguments arrive in registers (esi = text, edi = slot), nothing on the
// stack, bare `ret`, no answer (callers in frontend/labelfile.cpp and
// labelfile2.cpp already pass them with NFS_PASS_ESI_EDI_CDECL_R).

void ReplaceBody_5b66c0(const char* text, char** slot) {
    ::nfs::memory::runtime::Release(*slot);
    *slot = nullptr;
    if (text == nullptr) {
        return;
    }
    const unsigned size = ::nfs::TextLength(text) + 1u;
    char* const copy =
        static_cast<char*>(memory::runtime::Allocate(size));
    *slot = copy;
    ::nfs::CopyText(copy, text);
}

}  // namespace

NFS_TAKE_ESI_EDI_CDECL_R(0, void, Replace_5b66c0,
                         ([[maybe_unused]] const char* text,
                          [[maybe_unused]] char** slot),
                         ReplaceBody_5b66c0)

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b66c0, nfs::frontend::Replace_5b66c0);
NFS_DIAGNOSTIC_CODE(0x005b66c0, nfs::frontend::Replace_5b66c0);
