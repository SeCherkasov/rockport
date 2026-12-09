#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/class_008a14d0.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



// 0x00574C20 -- the widget slot that answers a pointer position: is it inside
// my box, and if it is, tell the object about it.
//
// The body sits in thirteen vtables, at slot 2 of most of them and at 16, 18,
// 30, 44 and 45 of the taller ones, which is what a base-class virtual looks
// like once the derived tables have grown past it. That is also why it is one
// of the few bodies in this band with no direct caller at all.
//
// The box is four words of the object -- +0x0C and +0x10 as the origin, +0x14
// and +0x18 as the span -- and the original copies all four into its own frame
// before the test, laying them out as two pairs and handing the pairs over as
// pointers. 0x005158B0 reads them as floats; nothing here does, and the words
// are moved with `mov` from beginning to end, never through the coprocessor.
// They are carried as words for that reason: a float copy on i386 is free to
// go through x87, and a signalling NaN that goes through x87 comes out quiet.
//
// 0x005158B0 is ours -- math/geom7.cpp registered it as PointInsideSpannedBox
// -- so it is reached with `CodeAt`, the way frontend/evaluatebounds.cpp
// reaches it: the original asks by address at 0x00574C56, and so does this.
//
// The notification is a real vtable call and not a flat table of pointers:
// `mov edx,DWORD PTR [esi]` takes the table out of the object and
// `call DWORD PTR [edx+0x4]` picks slot 1, with `mov ecx,esi` right before it.
// Two words go on the stack -- the context the caller handed us and the key
// 0x0C407210 -- and the callee cleans them, so it is thiscall.

namespace nfs::frontend {
namespace {

// 0x005158B0: is the point inside the box the origin and the span describe?
// cdecl, four arguments, the answer in al. The first two are floats there and
// words here for the reason spelled out above; the slot on the stack is the
// same four bytes either way.
using InsideFn = unsigned char(unsigned x, unsigned y, const void* origin,
                               const void* span);

// Slot 1 of the object's own table: the object, the caller's context and the
// key. `ret 8` on the far side, hence thiscall.
using AnnounceFn = void NFS_THISCALL(void* self, void* context, unsigned key);

}  // namespace

// 0x00574C20, 90 bytes, thiscall (`ret 0xc` -- three stack arguments).
void NFS_THISCALL AnnouncePointInsideBox(void* self, void* context, unsigned x,
                                         unsigned y) {
    auto* const widget = static_cast<::nfs::frontend::Class_008A14D0*>(self);
    const unsigned origin[2] = {widget->field_c,
                                widget->field_10};
    const unsigned span[2] = {widget->field_14,
                              widget->field_18};

    if (::nfs::CodeAt<InsideFn>(0x005158b0u)(x, y, origin, span) == 0) {
        return;
    }

    AnnounceFn* const slot =
        reinterpret_cast<AnnounceFn**>(*static_cast<void**>(self))[1];
    slot(self, context, 0x0c407210u);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00574c20, nfs::frontend::AnnouncePointInsideBox);
NFS_DIAGNOSTIC_CODE(0x00574c20, nfs::frontend::AnnouncePointInsideBox);
