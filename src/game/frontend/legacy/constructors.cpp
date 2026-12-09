#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend
namespace nfs::str {
unsigned HashFormatted(const char* format, ...);
}  // namespace nfs::str


// Screen-layer constructors and binding dispatch.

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


}  // namespace


// 0x005BEAA0 -- this in ecx, four words on the stack, `ret 0x10`.
//
// Two controllers get first refusal, each only for the kind of command its own
// word at +0x18 names -- four for the first, six for the second -- and each
// takes the command back if it handled it. What is left walks the list at
// +0x3C of the command, whose links are at +0x04 and whose subject is at
// +0x0C, and the first link whose subject is the one asked for takes it.
//
// The list walk has a second test against zero right after the match. It can
// never fire: the value tested is what the comparison above it just found to
// be a live link. It is written out because the original writes it out.
void NFS_THISCALL DispatchCommand_5beaa0(void* self, void* command,
                                         void* context, void* subject,
                                         void* extra) {
    using TryFn = unsigned char NFS_THISCALL(void*, void*, void*, void*);

    if (At<unsigned>(command, 0x18) == 4u) {
        if (::nfs::CodeAt<TryFn>(0x005b7a70u)(self, command, context,
                                              subject) != 0u) {
            return;
        }
    }
    if (At<unsigned>(command, 0x18) == 6u) {
        if (::nfs::CodeAt<TryFn>(0x005bbb90u)(self, command, context,
                                              subject) != 0u) {
            return;
        }
    }

    void* link = At<void*>(command, 0x3c);
    while (link != nullptr) {
        if (At<void*>(link, 0xc) == subject) {
            if (link == nullptr) {
                return;
            }
            // 0x005BBC00 is ours now:
            // nfs::frontend::ApplyTextCommands_5bbc00 in
            // src/game/frontend/text/textcommands.cpp -- CodeAt, not OriginalAt.
            // `mov ebx,ecx` at 0x005BBC0C and `ret 0x10` at 0x005BBE0C: this
            // in ecx and four stack words, which is what both sides say.
            ::nfs::CodeAt<void NFS_THISCALL(void*, void*, void*, void*,
                                                void*)>(0x005bbc00u)(
                self, link, command, context, extra);
            return;
        }
        link = At<void*>(link, 0x4);
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005beaa0, nfs::frontend::DispatchCommand_5beaa0);
NFS_DIAGNOSTIC_CODE(0x005beaa0, nfs::frontend::DispatchCommand_5beaa0);
