#include "game/frontend/widgets/festring.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/widgets/fe_toggle_widget.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/class_008a1450.h"
#include "game/frontend/widgets/iconscroller.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL PostZero_516a20(void* self);;
using PostZero_516a20Fn = void* NFS_THISCALL(void* self);;
}  // namespace nfs::frontend

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL RelayIndexedMessage_5724d0(void* self, unsigned message, unsigned, unsigned, unsigned);
void VisitPackage_5167e0(void* package);
void* PayloadOf_5720b0(void* self);
}  // namespace nfs::frontend
namespace nfs::memory {
void HeapFree(void* block);
}  // namespace nfs::memory
namespace nfs::stl {
void* NFS_THISCALL RingNodeAt_45d380(void* head, unsigned count);
}  // namespace nfs::stl
namespace nfs::str {
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str


// Construct, Destroy, Grey, ItemAt and others, zFe2.obj.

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


}  // namespace nfs::frontend


namespace nfs::frontend {
namespace {
// 0x00516A20 answers in eax; the named seat drops it.
using Plain516a20Fn = void* NFS_THISCALL(void* self);

}  // namespace


}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {

// Node behind a link word at +offset of a node: link - 4, or null.
inline unsigned char* NodeAt(void* node, unsigned offset) {
    unsigned char* const link = At<unsigned char*>(node, offset);
    return link != nullptr ? link - 4 : nullptr;
}

}  // namespace

// 0x005879F0, 192 bytes. Scrolls the icon panel one step: only when there
// are more options (0x45d3a0 with null) than the visible count +0xC0. A
// step of -1 walks back (links at +0x8) from the current option +0xC
// until the first of [+0x2C]+0x4, a step of 1 forward (+0x4) until the
// last of [+0x30]+0x8, each stopping early at an option whose byte +0x20
// is clear. A landing option with +0x20 clear that differs from the
// current one is selected through slot +0x28 and +0x2A set.
// Thiscall, one stack word, `ret 0x4`.


}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x00587AB0, 168 bytes. Scrolls the icon panel one step with wrap-around:
// only when there are more options (0x45d3a0 with null) than the visible
// count +0xC0. A step of -1 goes back (links at +0x8) from the current
// option +0xC, restarting from [+0x30] once the first of [+0x2C]+0x4 is
// passed; a step of 1 goes forward (+0x4), restarting from [+0x2C] past
// the last of [+0x30]+0x8. Options whose byte +0x20 is set are skipped.
// A landing option that differs from the current one is selected through
// slot +0x28 and +0x2A set. Thiscall, one stack word, `ret 0x4`.


}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x00588280, 33 bytes. The item numbered from 1 in the list at +0x2C:
// 0 answers null; otherwise node `index - 1` (0x45D380, thiscall, one
// word) minus its four-byte link offset, or null for no node. Thiscall,
// one stack word, `ret 0x4`.
void* NFS_THISCALL ItemAt_588280(void* self, unsigned index) {
    using NodeFn = void* NFS_THISCALL(void* head, unsigned count);
    if (index == 0) {
        return nullptr;
    }
    unsigned char* const node =
        static_cast<unsigned char*>(::nfs::Named<NodeFn>(&::nfs::stl::RingNodeAt_45d380)(
            static_cast<unsigned char*>(self) + 0x2c, index - 1));
    if (node == nullptr) {
        return nullptr;
    }
    return node - 4;
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x00574B80, 56 bytes. Plays script 0x7AB5521A (start 1) on the object at
// +0x2C through FEngSetScript (0x00514D10, cdecl), calls the member at
// +0x5C through its slot +0x1C, then plays the same script on +0x24 when
// that is set. thiscall, bare `ret`.

// 0x0050F7A0, 55 bytes. VOScreenPosHoriz::Act: the first word is never
// read. 0x00574BC0 (thiscall, `ret 0x4`) takes the second; the render
// target of [0x0091CF90]+0x10 gets the word +0x84 at +0x2C, byte +0x2A is
// set, then slot +0x38 takes the second word and slot +0xC runs.
// thiscall, `ret 0x8`.

// 0x005894C0, 55 bytes. +0x58 takes FEHashUpper (0x005AF1C0, cdecl) of
// the text at 0x008A1448, byte +0x28 is set, 0x00574550 (thiscall,
// `ret 0x4`) takes the word +0x54, and script 0x7AB5521A (start 1) is
// played on +0x5C through FEngSetScript (0x00514D10, cdecl). thiscall,
// bare `ret`.
using Hash5894c0Fn = unsigned(const char* text);

void NFS_THISCALL Setup_5894c0(void* self) {
    auto* const object = static_cast<::nfs::frontend::Class_008A1450*>(self);
    At<unsigned>(self, 0x58) = ::nfs::Named<Hash5894c0Fn>(&::nfs::str::HashUpperUnsigned)(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A1448)));
    At<unsigned char>(self, 0x28) = 1;
    static_cast<::nfs::frontend::FEToggleWidget*>(self)->SetScript(At<unsigned>(self, 0x54));
    ::nfs::frontend::FEObject::SelectScriptByHash(
        reinterpret_cast<::nfs::frontend::FEObject*>(object->field_5c), 0x7ab5521au, 1);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x00589500, 52 bytes. The pair of 0x005894C0: +0x58 takes FEHashUpper of
// "GREY" (0x008A0BB0), byte +0x28 is cleared, 0x00574550 (thiscall,
// `ret 0x4`) takes that same hash, and script 0x36819D93 (start 1) is
// played on +0x5C. thiscall, bare `ret`.
void NFS_THISCALL Grey_589500(void* self) {
    auto* const object = static_cast<::nfs::frontend::Class_008A1450*>(self);
    const unsigned hash = ::nfs::Named<Hash5894c0Fn>(&::nfs::str::HashUpperUnsigned)(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A0BAC, 0x4)));
    At<unsigned>(self, 0x58) = hash;
    At<unsigned char>(self, 0x28) = 0;
    static_cast<::nfs::frontend::FEToggleWidget*>(self)->SetScript(hash);
    ::nfs::frontend::FEObject::SelectScriptByHash(
        reinterpret_cast<::nfs::frontend::FEObject*>(object->field_5c), 0x36819d93u, 1);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00588280, nfs::frontend::ItemAt_588280);
NFS_DIAGNOSTIC_CODE(0x00588280, nfs::frontend::ItemAt_588280);
NFS_BIND_CODE(0x005894c0, nfs::frontend::Setup_5894c0);
NFS_DIAGNOSTIC_CODE(0x005894c0, nfs::frontend::Setup_5894c0);
NFS_BIND_CODE(0x00589500, nfs::frontend::Grey_589500);
NFS_DIAGNOSTIC_CODE(0x00589500, nfs::frontend::Grey_589500);
