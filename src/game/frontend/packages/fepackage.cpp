#include "core/field.h"
#include "game/frontend/widgets/feobject.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/text/fewidestring.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
unsigned char NFS_THISCALL ScrollNext_5a8c50(void* self);;
using ScrollNext_5a8c50Fn = unsigned char NFS_THISCALL(void* self);;
}  // namespace nfs::frontend

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL DispatchEdgeCode_5a8cb0(void* self);
}  // namespace nfs::frontend
namespace nfs::memory {
void HeapFree(void* block);
}  // namespace nfs::memory



// FEPackage, zFEng.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace


}  // namespace nfs::frontend

// Small zFEng.obj / zFe.obj / zFe2.obj bodies gathered from the bottom of
// the 60..99-byte queue.

namespace nfs::frontend {
// 0x00589A70, 63 bytes. Shows or hides the object at +0x40: on a set flag
// FEngSetVisible (0x00514CC0, cdecl) and the script 0x001CA7C0, on a
// clear one FEngSetInvisible (0x00514C70) and the script 0x0016A259,
// either through FEngSetScript (0x00514D10, cdecl: object, hash, 1).
// Thiscall, `ret 0x4`.

void NFS_THISCALL Show_589a70(void* self, bool shown) {
    void* const object = At<void*>(self, 0x40);
    if (shown) {
        FEObject::ShowTree(reinterpret_cast<FEObject*>(object));
        ::nfs::frontend::FEObject::SelectScriptByHash(
            reinterpret_cast<::nfs::frontend::FEObject*>(object), 0x001ca7c0u, 1);
        return;
    }
    FEObject::HideTree(reinterpret_cast<FEObject*>(object));
    ::nfs::frontend::FEObject::SelectScriptByHash(
        reinterpret_cast<::nfs::frontend::FEObject*>(object), 0x0016a259u, 1);
}

// 0x00598D90, 63 bytes. Variadic front of DialogInterface::ShowTwoButtons
// (0x00598AE0, cdecl, twelve words): the first seven words pass as they
// are, then two zeros, the eighth and ninth words, and the va_list of
// what follows; the answer is passed back. Cdecl, variadic, bare `ret`.
using Show598d90Fn = int(unsigned a, unsigned b, unsigned c, unsigned d,
                         unsigned e, unsigned f, unsigned g, unsigned zero,
                         unsigned none, unsigned h, const char* format,
                         __builtin_va_list args);

int ShowTwoButtons_598d90(unsigned a, unsigned b, unsigned c, unsigned d,
                          unsigned e, unsigned f, unsigned g, unsigned h,
                          const char* format, ...) {
    __builtin_va_list args;
    __builtin_va_start(args, format);
    const int answer = ::nfs::CodeAt<Show598d90Fn>(0x00598ae0u)(
        a, b, c, d, e, f, g, 0u, 0u, h, format, args);
    __builtin_va_end(args);
    return answer;
}

// 0x00514270, 64 bytes. Scrolls the list by the sign of the step: the
// scroller at +0x34 goes back (Scrollerina::ScrollPrev 0x005A8CB0) on a
// negative step and forward (ScrollNext 0x005A8C50) on a positive one,
// both thiscall with no stack words; the slot at +0x60, when set, gets
// the script 0x249DB7B7 (ScrollerSlot::SetScript 0x00586760, thiscall,
// `ret 0x4`), and the scroller is updated with 1 (Scrollerina::Update
// 0x005926B0, thiscall, `ret 0x4`). Thiscall, `ret 0x4`.
using Scroll514270MoveFn = void NFS_THISCALL(void* scroller);
// 0x005A8C50 answers in eax; the named seat drops it.
using Scroll514270Step5a8c50Fn = unsigned char NFS_THISCALL(void* scroller);
using Scroll514270ScriptFn = void NFS_THISCALL(void* slot, unsigned hash);
using Scroll514270UpdateFn = void NFS_THISCALL(void* scroller, bool now);

void NFS_THISCALL Scroll_514270(void* self, int step) {
    unsigned char* const scroller = static_cast<unsigned char*>(self) + 0x34;
    if (step < 0) {
        ::nfs::Named<Scroll514270MoveFn>(&::nfs::frontend::DispatchEdgeCode_5a8cb0)(scroller);
    } else if (step > 0) {
        ::nfs::Named<::nfs::frontend::ScrollNext_5a8c50Fn>(&::nfs::frontend::ScrollNext_5a8c50)(scroller);
    }
    void* const slot = At<void*>(self, 0x60);
    if (slot != nullptr) {
        ::nfs::CodeAt<Scroll514270ScriptFn>(0x00586760u)(slot, 0x249db7b7u);
    }
    ::nfs::CodeAt<Scroll514270UpdateFn>(0x005926b0u)(scroller, true);
}

// 0x00571F70, 64 bytes. Releases the widget's parts: the object at +0x1C
// is deleted through its vtable slot 0 with 1 (thiscall, one word) and
// the field cleared; the object at +0x20, when set, has its +0x40
// cleared and the field is cleared; when the record at +0x18 has the id
// 0x00030210, the block at +0x14 goes to Heap_Free (0x004655F0, cdecl)
// and the field is cleared. Thiscall, bare `ret`.
using Release571f70DeleteFn = void NFS_THISCALL(void* self, int flags);
using Release571f70FreeFn = void(void* block);

void NFS_THISCALL Release_571f70(void* self) {
    void* const owned = At<void*>(self, 0x1c);
    if (owned != nullptr) {
        Slot<Release571f70DeleteFn>(owned, 0x0)(owned, 1);
    }
    void* const linked = At<void*>(self, 0x20);
    At<void*>(self, 0x1c) = nullptr;
    if (linked != nullptr) {
        At<void*>(linked, 0x40) = nullptr;
    }
    At<void*>(self, 0x20) = nullptr;
    if (At<unsigned>(At<void*>(self, 0x18), 0x0) == 0x00030210u) {
        ::nfs::Named<Release571f70FreeFn>(&::nfs::memory::HeapFree)(
            At<void*>(self, 0x14));
        At<void*>(self, 0x14) = nullptr;
    }
}

// 0x005AF270, 64 bytes. Drops a hashed entry's object: when the entry's
// object at +0x14 is set, it is unlinked from its bucket -- the 16-byte
// list at [+0x8] indexed by the entry's hash at +0x10 modulo the count
// at +0x4 (unsigned `div`; FEMinList::RemNode 0x005AEF40, thiscall,
// `ret 0x4`) -- then, re-read, deleted through its vtable slot 0 with 1
// when still set, and the field cleared. Thiscall, `ret 0x4`.
using Drop5af270RemoveFn = void NFS_THISCALL(void* list, void* node);
using Drop5af270DeleteFn = void NFS_THISCALL(void* self, int flags);

void NFS_THISCALL Drop_5af270(void* self, void* entry) {
    void* const object = At<void*>(entry, 0x14);
    if (object == nullptr) {
        return;
    }
    const unsigned bucket =
        At<unsigned>(entry, 0x10) % At<unsigned>(self, 0x4);
    ::nfs::CodeAt<Drop5af270RemoveFn>(0x005aef40u)(
        At<unsigned char*>(self, 0x8) + bucket * 16u, object);
    void* const again = At<void*>(entry, 0x14);
    if (again != nullptr) {
        Slot<Drop5af270DeleteFn>(again, 0x0)(again, 1);
    }
    At<void*>(entry, 0x14) = nullptr;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00589a70, nfs::frontend::Show_589a70);
NFS_DIAGNOSTIC_CODE(0x00589a70, nfs::frontend::Show_589a70);
NFS_BIND_CODE(0x00598d90, nfs::frontend::ShowTwoButtons_598d90);
NFS_DIAGNOSTIC_CODE(0x00598d90, nfs::frontend::ShowTwoButtons_598d90);
NFS_BIND_CODE(0x00514270, nfs::frontend::Scroll_514270);
NFS_DIAGNOSTIC_CODE(0x00514270, nfs::frontend::Scroll_514270);
NFS_BIND_CODE(0x00571f70, nfs::frontend::Release_571f70);
NFS_DIAGNOSTIC_CODE(0x00571f70, nfs::frontend::Release_571f70);
NFS_BIND_CODE(0x005af270, nfs::frontend::Drop_5af270);
NFS_DIAGNOSTIC_CODE(0x005af270, nfs::frontend::Drop_5af270);
