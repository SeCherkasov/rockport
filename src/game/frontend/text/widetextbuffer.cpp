#include "game/frontend/original_data/window_and_text_slots.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/class_008c2670.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep53 {
}  // namespace nfs::sweep53



// A wide text copied into the static 0x80-byte buffer at 0x009BDD60 under
// the lock of the object at +0x14. No caller or table names the body in
// the database.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

// `rep movsw`, which fill.h does not have: the original copies the text a
// word at a time.
inline void CopyHalfWords(void* destination, const void* source,
                          unsigned count) {
    __asm__ __volatile__("rep movsw"
                         : "+D"(destination), "+S"(source), "+c"(count)
                         :
                         : "memory");
}

}  // namespace

// Slots 0x0C and 0x10 of the object at +0x14: thiscall, bare `ret`.
using Lock7f7605Fn = void NFS_THISCALL(void* object);
// 0x007F5E04: cdecl, two words (6 and 0 here), a wide text.
using Text7f7605Fn = const void*(int kind, int zero);
// 0x007F5FE3: cdecl, one word, the length of a wide string (null: 0).
using Length7f7605Fn = unsigned(const void* text);

// 0x007F7605, 78 bytes (the database adds the lone `ret` at 0x007F7653).
// Under slot 0x0C / slot 0x10 of the object at +0x14: the 0x80 bytes at
// 0x009BDD60 are cleared (`rep stosd`), and the text 0x007F5E04 gives for
// (6, 0) copied in without its terminator (`rep movsw` over the length
// from 0x007F5FE3). The stack word is never read. thiscall, one stack
// word, `ret 0x4`, the buffer's address in eax.
void* NFS_THISCALL CopyText_7f7605(void* self, unsigned unused) {
    auto* const obj = static_cast<::nfs::frontend::Class_008C2670*>(self);
    (void)unused;
    void* const guard = obj->field_14;
    Slot<Lock7f7605Fn>(guard, 0xc)(guard);
    void* const buffer = reinterpret_cast<void*>(NFS_AT(wideTextCopyBuffer));
    ::nfs::FillWords(buffer, 0u, 0x20u);
    const void* const text =
        ::nfs::CodeAt<Text7f7605Fn>(0x007f5e04u)(6, 0);
    const unsigned length =
        ::nfs::CodeAt<Length7f7605Fn>(0x007f5fe3u)(text);
    CopyHalfWords(buffer, text, length);
    void* const again = obj->field_14;
    Slot<Lock7f7605Fn>(again, 0x10)(again);
    return buffer;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007f7605, nfs::frontend::CopyText_7f7605);
NFS_DIAGNOSTIC_CODE(0x007f7605, nfs::frontend::CopyText_7f7605);
