#include "game/frontend/widgets/feobject.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/class_0089c360.h"

// RefreshLinkedEntries, zFe.obj.

namespace nfs::sweep07 {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::sweep07

// Already ours, reached by name. The six live in nfs::unknown
// (frontend/nodewalk.cpp), so that is where they are declared: the mangled name
// carries the namespace, and a declaration in ours would name a function that
// nothing defines.
namespace nfs::frontend {
}  // namespace nfs::frontend


// Already ours, reached by name (see frontend/widgets.cpp).
namespace nfs::frontend {
void NFS_THISCALL Deactivate_5743f0(void* self);
}  // namespace nfs::frontend

namespace nfs::sweep07 {
// 0x0051F8A0. When both +0x48 and +0x49 are zero, activates the
// 0x163c76 entry on up to three linked objects (+0x2c, +0x44, +0x24) in
// turn -- each guarded only by its own pointer being non-null. Otherwise it
// calls Deactivate_5743f0(self) (already ours, frontend/widgets.cpp) and
// then activates the 0x6ebbfb68 entry on +0x44 alone.
void NFS_THISCALL RefreshLinkedEntries(void* self) {
    auto* const object = static_cast<::nfs::frontend::Class_0089C360*>(self);
    if (object->field_48 == 0 &&
        object->field_49 == 0) {
        void* const a = object->field_2c;
        if (a != nullptr) {
            void* const entry =
                static_cast<::nfs::frontend::FEObject*>(a)->FindScript(reinterpret_cast<const void*>(0x00163c76u));
            if (entry != nullptr) {
                static_cast<::nfs::frontend::FEObject*>(a)->MakeScriptCurrent(entry, 0);
                At<unsigned>(entry, 0x10) = 0;
            }
        }

        void* const b = object->field_44;
        if (b != nullptr) {
            void* const entry =
                static_cast<::nfs::frontend::FEObject*>(b)->FindScript(reinterpret_cast<const void*>(0x00163c76u));
            if (entry != nullptr) {
                static_cast<::nfs::frontend::FEObject*>(b)->MakeScriptCurrent(entry, 0);
                At<unsigned>(entry, 0x10) = 0;
            }
        }

        void* const c = object->field_24;
        if (c == nullptr) {
            return;
        }
        void* const entry =
            static_cast<::nfs::frontend::FEObject*>(c)->FindScript(reinterpret_cast<const void*>(0x00163c76u));
        if (entry != nullptr) {
            static_cast<::nfs::frontend::FEObject*>(c)->MakeScriptCurrent(entry, 0);
            At<unsigned>(entry, 0x10) = 0;
        }
        return;
    }

    nfs::frontend::Deactivate_5743f0(self);
    void* const d = object->field_44;
    if (d == nullptr) {
        return;
    }
    void* const entry =
        static_cast<::nfs::frontend::FEObject*>(d)->FindScript(reinterpret_cast<const void*>(0x6ebbfb68u));
    if (entry != nullptr) {
        static_cast<::nfs::frontend::FEObject*>(d)->MakeScriptCurrent(entry, 0);
        At<unsigned>(entry, 0x10) = 0;
    }
}

}  // namespace nfs::sweep07

NFS_BIND_CODE(0x0051f8a0, nfs::sweep07::RefreshLinkedEntries);
NFS_DIAGNOSTIC_CODE(0x0051f8a0, nfs::sweep07::RefreshLinkedEntries);
