#include "game/frontend/save/memcard_prompt_text.h"
#include "game/frontend/text/fewidestring.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// SetWideText, zFe.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00527740, 77 bytes. Sets a wide text on the two strings at +0x30 and
// +0x34 (FEWideString::operator= at +0x64, 0x005BCD20, thiscall,
// `ret 0x4`, then flags 0x400002 at +0x1C), each only when both it and
// the text are there, and sizes the screen to the text
// (UIMemcardBase::FindScreenSize, 0x00519670, thiscall, `ret 0x4`).
// thiscall, `ret 0x4`.

void NFS_THISCALL SetWideText_527740(void* self, const void* text) {
    unsigned char* const first = At<unsigned char*>(self, 0x30);
    if (text != nullptr && first != nullptr) {
        reinterpret_cast<FEWideString*>(first + 0x64)->AssignWide(
            static_cast<const unsigned short*>(text));
        At<unsigned>(first, 0x1c) |= 0x400002u;
    }
    unsigned char* const second = At<unsigned char*>(self, 0x34);
    if (second != nullptr && text != nullptr) {
        reinterpret_cast<FEWideString*>(second + 0x64)->AssignWide(
            static_cast<const unsigned short*>(text));
        At<unsigned>(second, 0x1c) |= 0x400002u;
    }
    MemcardPromptText::ChooseDuration(self, static_cast<const unsigned short*>(text));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00527740, nfs::frontend::SetWideText_527740);
NFS_DIAGNOSTIC_CODE(0x00527740, nfs::frontend::SetWideText_527740);
