#include "game/frontend/widgets/feobject.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/class_0089c360.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"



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

using PlainFn = void NFS_THISCALL(void* self);

}  // namespace

// 0x0051F7B0. Thiscall, no stack words, `ret`; slot 14 of the table at
// 0x0089C334. The widget at +0x2C takes the value at +0x3C into its +0x60
// with flag 0x400000, is shown to the listener at 0x0091DD08 (its slot 0)
// and loses flag 0x2. The byte at +0x48 then picks the script, 0x6EBBFB68
// when set and 0x00163C76 when not, and it is started on the object at +0x44
// and on the widget, unless the widget's +0x54 holds a script whose +0x30
// is 0x249DB7B7. A started script has its +0x10 cleared.
using WidgetListenerFn = void NFS_THISCALL(void* self, void* widget);
namespace {

void StartWidgetScript(void* object, unsigned key) {
    void* const script =
        static_cast<FEObject*>(object)->FindScript(
            reinterpret_cast<const void*>(key));
    if (script != nullptr) {
        static_cast<FEObject*>(object)->MakeScriptCurrent(script, 0);
        At<unsigned>(script, 0x10) = 0u;
    }
}

}  // namespace

void NFS_THISCALL Show_51f7b0(void* self) {
    auto* const entry = static_cast<::nfs::frontend::Class_0089C360*>(self);
    void* const widget = entry->field_2c;
    const unsigned value = entry->field_3c;
    if (widget != nullptr) {
        At<unsigned>(widget, 0x1c) |= 0x400000u;
        At<unsigned>(widget, 0x60) = value;
        void* const listener = NFS_OBJ(bss_0091DD08);
        if (listener != nullptr) {
            Slot<WidgetListenerFn>(listener, 0x0)(listener, widget);
        }
        At<unsigned>(widget, 0x1c) =
            (At<unsigned>(widget, 0x1c) & ~0x2u) | 0x400000u;
    }
    const unsigned key =
        entry->field_48 != 0 ? 0x6ebbfb68u : 0x00163c76u;
    void* const object = entry->field_44;
    if (object != nullptr) {
        StartWidgetScript(object, key);
    }
    void* const shown = entry->field_2c;
    if (shown == nullptr) {
        return;
    }
    void* const current = At<void*>(shown, 0x54);
    if (current != nullptr && At<unsigned>(current, 0x30) == 0x249db7b7u) {
        return;
    }
    StartWidgetScript(shown, key);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0051f7b0, nfs::frontend::Show_51f7b0);
NFS_DIAGNOSTIC_CODE(0x0051f7b0, nfs::frontend::Show_51f7b0);
