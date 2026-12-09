#include "game/frontend/language/language_services.h"
#include "game/frontend/save/memcard_prompt_text.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
}  // namespace nfs::str



// SetTitle, zFe.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}
// 0x0056BC10 GetLocalizedString: cdecl, one word.

}  // namespace

// 0x005277F0, 2 048-byte local. For each of the two objects at +0x30 and
// +0x34 (null skipped): flag 0x400000 set in +0x1C, the hash stored at
// +0x60, the listener at 0x0091DD08 (null skipped) told through its first
// slot (thiscall, the object as its one word), then +0x1C reread, bit 1
// cleared and 0x400000 set again. The localized string of the hash is
// copied with bStrCpy_Dup2 (0x004611C0, cdecl, two words) into the buffer
// and handed to UIMemcardBase::FindScreenSize (0x00519670, thiscall,
// `ret 0x4`). thiscall, one stack word, `ret 0x4`.
using Notify5277f0Fn = void NFS_THISCALL(void* listener, void* object);
using Copy5277f0Fn = void(char* destination, const char* source);

void NFS_THISCALL SetTitle_5277f0(void* self, unsigned hash) {
    for (unsigned offset = 0x30; offset <= 0x34; offset += 4) {
        void* const object = At<void*>(self, offset);
        if (object == nullptr) {
            continue;
        }
        At<unsigned>(object, 0x1c) |= 0x400000u;
        At<unsigned>(object, 0x60) = hash;
        void* const listener = NFS_OBJ(bss_0091DD08);
        if (listener != nullptr) {
            Slot<Notify5277f0Fn>(listener, 0x0)(listener, object);
        }
        At<unsigned>(object, 0x1c) =
            (At<unsigned>(object, 0x1c) & 0xfffffffdu) | 0x400000u;
    }
    char text[0x800];
    const char* const localized =
        ::nfs::frontend::language::LookupText(hash);
    ::nfs::CodeAt<Copy5277f0Fn>(0x004611c0u)(text, localized);
    MemcardPromptText::ChooseDuration(self, reinterpret_cast<const unsigned short*>(text));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005277f0, nfs::frontend::SetTitle_5277f0);
NFS_DIAGNOSTIC_CODE(0x005277f0, nfs::frontend::SetTitle_5277f0);
