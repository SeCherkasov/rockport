#include "core/field.h"
#include "game/frontend/widgets/feobject.h"
#include "game/memory/scalar_deleting_storage.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/map/map_item.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// A frontend widget constructor from zFe.obj.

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

unsigned char* Shift(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

}  // namespace

// 0x0052F500, 180 bytes. Widget constructor. thiscall, six stack words,
// `ret 0x18`, answers this. By frame arithmetic (one push before all but
// the first read): the first word goes to +0x2C and to the test, the
// second (the FE object) to +0xC, the third and fourth point at two-word
// pairs copied to +0x10 and +0x20, the fifth goes to +0x28 and the sixth
// to +0x30. The vtable is 0x0089C344 and the byte +0x34 starts clear.
//
// 0x0056D540 (thiscall, `ret 0x4`, byte answer) on +0x38 of the settings
// at +0x10 of the object at 0x0091CF90 tests the first word: zero sets
// +0x34 and hides the object with FEngSetInvisible (0x00514C70, cdecl),
// non-zero clears it and shows it with FEngSetVisible (0x00514CC0, cdecl).
// Then 0x00515520 (cdecl, three words) reads the object's extent into +0x18
// and +0x1C, 0x00525050 (cdecl, three words) places it at the words +0x10
// and +0x14, and FEngSetRotationZ (0x00514E20, cdecl, two words) takes the
// word +0x28.
using Widget52f500TestFn = unsigned char NFS_THISCALL(void* self,
                                                      unsigned value);
using Widget52f500ExtentFn = void(void* object, void* width, void* height);
using Widget52f500PlaceFn = void(void* object, unsigned x, unsigned y);
using Widget52f500TurnFn = void(void* object, unsigned angle);

void* NFS_THISCALL Construct_52f500(void* self, unsigned first, void* object,
                                    const unsigned* third,
                                    const unsigned* fourth, unsigned fifth,
                                    unsigned sixth) {
    auto* const obj = static_cast<MapItem*>(self);
    obj->field_c = object;
    obj->field_0 = NFS_AT(rdata_0089C334, 0x10);
    obj->field_10 = third[0];
    obj->field_14 = third[1];
    obj->field_20 = fourth[0];
    obj->field_24 = fourth[1];
    obj->field_28 = fifth;
    obj->field_30 = sixth;
    obj->field_2c = first;
    obj->field_34 = 0;
    void* const settings = At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10);
    if (CodeAt<Widget52f500TestFn>(0x0056d540u)(Shift(settings, 0x38),
                                                first) == 0) {
        void* const target = obj->field_c;
        obj->field_34 = 1;
        FEObject::HideTree(reinterpret_cast<FEObject*>(target));
    } else {
        void* const target = obj->field_c;
        obj->field_34 = 0;
        FEObject::ShowTree(reinterpret_cast<FEObject*>(target));
    }
    ::nfs::CodeAt<Widget52f500ExtentFn>(0x00515520u)(obj->field_c,
                                              Shift(self, 0x18),
                                              Shift(self, 0x1c));
    ::nfs::CodeAt<Widget52f500PlaceFn>(0x00525050u)(obj->field_c,
                                             obj->field_10,
                                             obj->field_14);
    ::nfs::CodeAt<Widget52f500TurnFn>(0x00514e20u)(obj->field_c,
                                            obj->field_28);
    return self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0052f500, nfs::frontend::Construct_52f500);
NFS_DIAGNOSTIC_CODE(0x0052f500, nfs::frontend::Construct_52f500);


namespace nfs::frontend {
namespace {

// These native dispatch stores leave the incoming machine reply intact.
template <unsigned EntryAddress>
__attribute__((naked, noipa))
void NFS_THISCALL RestoreMapItemDispatch(MapItem*) {
    asm volatile("movl $%c[table],%c[dispatch](%%ecx)\n\tret"
                 :
                 : [table] "i"(NFS_AT(rdata_0089C334, 0x10)),
                   [dispatch] "i"(offsetof(MapItem, field_0))
                 : "memory");
}

}  // namespace
}  // namespace nfs::frontend
NFS_BIND_CODE(0x0051efc0, nfs::frontend::RestoreMapItemDispatch<0x0051efc0>);
NFS_DIAGNOSTIC_CODE(0x0051efc0, nfs::frontend::RestoreMapItemDispatch<0x0051efc0>);
NFS_BIND_CODE(0x0051f050, nfs::memory::DeleteOwnedStorage<0x0051f050, &nfs::frontend::RestoreMapItemDispatch<0x0051efc0>>);
NFS_DIAGNOSTIC_CODE(0x0051f050, nfs::memory::DeleteOwnedStorage<0x0051f050, &nfs::frontend::RestoreMapItemDispatch<0x0051efc0>>);
NFS_BIND_CODE(0x0051f070, nfs::frontend::RestoreMapItemDispatch<0x0051f070>);
NFS_DIAGNOSTIC_CODE(0x0051f070, nfs::frontend::RestoreMapItemDispatch<0x0051f070>);
NFS_BIND_CODE(0x0052f640, nfs::memory::DeleteOwnedStorage<0x0052f640, &nfs::frontend::RestoreMapItemDispatch<0x0051f070>>);
NFS_DIAGNOSTIC_CODE(0x0052f640, nfs::memory::DeleteOwnedStorage<0x0052f640, &nfs::frontend::RestoreMapItemDispatch<0x0051f070>>);
NFS_BIND_CODE(0x0052f7c0, nfs::memory::DeleteOwnedStorage<0x0052f7c0, &nfs::frontend::RestoreMapItemDispatch<0x0052f7e0>>);
NFS_DIAGNOSTIC_CODE(0x0052f7c0, nfs::memory::DeleteOwnedStorage<0x0052f7c0, &nfs::frontend::RestoreMapItemDispatch<0x0052f7e0>>);
NFS_BIND_CODE(0x0052f7e0, nfs::frontend::RestoreMapItemDispatch<0x0052f7e0>);
NFS_DIAGNOSTIC_CODE(0x0052f7e0, nfs::frontend::RestoreMapItemDispatch<0x0052f7e0>);
