#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/widgets/date_entry_widget.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void ElementFarCorner_515140(void* element, float* across, float* down);
}  // namespace nfs::frontend
namespace nfs::math {
}  // namespace nfs::math



// HitTest, zFe2.obj.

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

}  // namespace

// 0x00574E50, 119 bytes. Hit test: the element +0x30 gives its far corner
// (0x515140); with the origin (+0xC, +0x10) the span is corner - origin,
// and 0x5158b0 tests the point (x, y) against it. On a hit the object's
// own slot +0x4 gets (message, 0xC407210). The point words pass through
// untouched. Thiscall, three stack words, `ret 0xc`; slot +0x4 pops two.
void NFS_THISCALL HitTest_574e50(void* self, unsigned message, unsigned x,
                                 unsigned y) {
    auto* const widget = static_cast<::nfs::frontend::DateEntryWidget*>(self);
    using CornerFn = void(void*, float*, float*);
    using InsideFn = bool (unsigned, unsigned, const void*,
                                   const void*);
    using NotifyFn = void NFS_THISCALL(void*, unsigned, unsigned);
    float origin[2];
    origin[0] = widget->field_c;
    origin[1] = widget->field_10;
    float span[2];
    ::nfs::Named<CornerFn>(&::nfs::frontend::ElementFarCorner_515140)(widget->field_30, &span[0], &span[1]);
    span[0] = span[0] - origin[0];
    span[1] = span[1] - origin[1];
    if (::nfs::CodeAt<InsideFn>(0x005158b0u)(x, y, span, origin) != 0) {
        Slot<NotifyFn>(self, 0x4)(self, message, 0x0c407210u);
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00574e50, nfs::frontend::HitTest_574e50);
NFS_DIAGNOSTIC_CODE(0x00574e50, nfs::frontend::HitTest_574e50);
