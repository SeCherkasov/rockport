#include "game/frontend/language/language_services.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// HandleToggle, zFe.obj.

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

}  // namespace

// 0x0056BC10 -- GetLocalizedString, cdecl.
// 0x00598970 -- posts a message box; variadic cdecl, seven fixed words.
using Post_50f6a0Fn = void(const char* screen, const void* style,
                           unsigned one, unsigned kind, unsigned first,
                           unsigned second, const char* text, ...);
// Slot +0x38 of the screen: thiscall, one word; slot +0xC: thiscall.
using Notify_50f6a0Fn = void NFS_THISCALL(void* self, unsigned message);
using Refresh_50f6a0Fn = void NFS_THISCALL(void* self);

// 0x0050F6A0, 108 bytes. Handles the two toggle messages 0x9120409E and
// 0xB5971BF1: flips the byte at 0x0091CA28 and, when it became set, posts
// the text 0x66886589 on `screen` (style 0x00890978, kind 0x417B2601).
// Every message then marks +0x2A, goes to slot +0x38 and slot +0xC is
// called. Thiscall, `ret 0x8`.
void NFS_THISCALL HandleToggle_50f6a0(void* self, const char* screen,
                                      unsigned message) {
    if (message == 0x9120409eu || message == 0xb5971bf1u) {
        const unsigned char set =
            NFS_OBJ(bss_0091CA28, .field_00) == 0 ? 1 : 0;
        NFS_OBJ(bss_0091CA28, .field_00) = set;
        if (set == 1) {
            const char* const text =
                ::nfs::frontend::language::LookupText(0x66886589u);
            ::nfs::CodeAt<Post_50f6a0Fn>(0x00598970u)(
                screen, reinterpret_cast<const void*>(NFS_AT(sharedZeroSentinel)), 1u,
                0x417b2601u, 0xffffffffu, 0xffffffffu, text);
        }
    }
    At<unsigned char>(self, 0x2au) = 1;
    Slot<Notify_50f6a0Fn>(self, 0x38u)(self, message);
    Slot<Refresh_50f6a0Fn>(self, 0xcu)(self);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0050f6a0, nfs::frontend::HandleToggle_50f6a0);
NFS_DIAGNOSTIC_CODE(0x0050f6a0, nfs::frontend::HandleToggle_50f6a0);
