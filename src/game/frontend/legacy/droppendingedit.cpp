#include "core/field.h"
#include "game/frontend/widgets/feobject.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/messages/genericmessage.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
bool Matches_514df0(void* owner, const void* key);;
using Matches_514df0Fn = bool(void* owner, const void* key);;
}  // namespace nfs::frontend

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// DropPendingEdit, zFe2.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// 0x00514DF0 -- cdecl, two stack arguments, bare `ret`, answer in al.
using CheckModeFn = bool (void* handle, void* mode);
// 0x00514DA0 -- cdecl, two stack arguments, bare `ret`, answer in al.
using IsReleasedFn = unsigned char(void* handle, unsigned id);
// 0x00514D10 -- cdecl, three stack arguments, bare `ret`.
// 0x00460C70 -- bStrCpy. cdecl, two stack arguments, bare `ret`.
using StringCopyFn = void(void* destination, const char* source);

}  // namespace

// ---------------------------------------------------------------------------
// 0x00567F80 -- slot 12 of vtable_008A2070: give up whatever the page was
// editing. thiscall, one stack argument that the body never reads, `ret 4`.
//
// +0x44 holds the count of pending characters and nothing happens while it is
// not positive. The gate below it is two tests written as one: the edit is
// dropped when the handle at +0x38 does not answer 0x00514DF0 for the mode at
// +0x8C, and also when it does but the byte at +0x90 is set and the counter at
// +0x48 is not zero. `test eax,eax; jbe` is `== 0` -- the carry is clear after
// a test, so jbe is jz.
//
// Dropping it means releasing the two handles at +0x38 and +0x40 under the id
// 0x0016A259 -- each released only when 0x00514DA0 says it is not already
// released -- and clearing the text at +0x4C to the empty string at 0x00890978
// with +0x44 zeroed alongside. The original defers both stack cleanups into a
// single `add esp,0x10`, which changes nothing here.
//
// +0x48 is raised on every path that reaches the end, gate taken or not.
void NFS_THISCALL DropPendingEdit_567f80(void* self, unsigned /*unused*/) {
    auto* const message = static_cast<GenericMessage*>(self);
    if (At<int>(self, 0x44) <= 0) return;

    const unsigned char answered = ::nfs::Named<::nfs::frontend::Matches_514df0Fn>(&::nfs::frontend::Matches_514df0)(
        message->field_38, At<void*>(self, 0x8c));

    bool drop = answered == 0;
    if (!drop && message->field_90 != 0 &&
        message->field_48 != 0)
        drop = true;

    if (drop) {
        void* const first = message->field_38;
        if (::nfs::CodeAt<IsReleasedFn>(0x00514da0u)(first, 0x0016a259u) == 0)
            ::nfs::frontend::FEObject::SelectScriptByHash(
                reinterpret_cast<::nfs::frontend::FEObject*>(message->field_38), 0x0016a259u, 1);

        At<unsigned>(self, 0x44) = 0;
        ::nfs::CodeAt<StringCopyFn>(0x00460c70u)(
            static_cast<unsigned char*>(self) + 0x4c,
            reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)));

        void* const second = message->field_40;
        if (::nfs::CodeAt<IsReleasedFn>(0x00514da0u)(second, 0x0016a259u) == 0)
            ::nfs::frontend::FEObject::SelectScriptByHash(
                reinterpret_cast<::nfs::frontend::FEObject*>(message->field_40), 0x0016a259u, 1);
    }

    ++message->field_48;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00567f80, nfs::frontend::DropPendingEdit_567f80);
NFS_DIAGNOSTIC_CODE(0x00567f80, nfs::frontend::DropPendingEdit_567f80);
