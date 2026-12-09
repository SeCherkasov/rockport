#include "game/memory/runtime_memory.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"



// SetText, zFEng.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x005B1480, 79 bytes. Replaces the owned string at +0x38: the old one
// goes back (0x00652B10, cdecl) and the field is cleared; a new text, when
// given, is copied into a block of its length plus one (0x00652AD0,
// cdecl). thiscall, `ret 0x4`.

void NFS_THISCALL SetText_5b1480(void* self, const char* text) {
    ::nfs::memory::runtime::Release(At<void*>(self, 0x38));
    At<char*>(self, 0x38) = nullptr;
    if (text == nullptr) {
        return;
    }
    auto* const copy = static_cast<char*>(
        memory::runtime::Allocate(::nfs::TextLength(text) + 1u));
    At<char*>(self, 0x38) = copy;
    ::nfs::CopyText(copy, text);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b1480, nfs::frontend::SetText_5b1480);
NFS_DIAGNOSTIC_CODE(0x005b1480, nfs::frontend::SetText_5b1480);
