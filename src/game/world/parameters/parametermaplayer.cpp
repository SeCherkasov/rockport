#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/world/parameters/parametermaplayer.h"
#include "game/containers/intrusive_list_disposal.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
void* GetAutoParameterAccessors_7585b0();
}  // namespace nfs::world



// ParameterMapLayer, zWorld.obj.

namespace nfs::world {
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

// 0x0075A5E0, 97 bytes. Unloads a parameter-map layer: the four words
// +0x8..+0x14 are cleared, then every accessor on the list at +0x20 (its
// link sits at +0x4 of the object; a null link names a null object) is
// told to unload through slot +0x8, unlinked when the word +0xC says it is
// linked, that word cleared, and -- when +0x10 is set -- its link appended
// to the automatic accessors' list (0x007585B0 answers the head).
// Thiscall, bare `ret`.
using Unload75a5e0SlotFn = void NFS_THISCALL(void* self);
using Unload75a5e0ListFn = void*();

void NFS_THISCALL Unload_75a5e0(void* self) {
    auto* const parameterMapLayer = static_cast<ParameterMapLayer*>(self);
    At<unsigned>(self, 0x8) = 0;
    parameterMapLayer->field_c = 0;
    parameterMapLayer->field_10 = 0;
    At<unsigned>(self, 0x14) = 0;
    void* const head = static_cast<unsigned char*>(self) + 0x20;
    while (At<void*>(head, 0x0) != head) {
        unsigned char* const link = At<unsigned char*>(head, 0x0);
        unsigned char* const object =
            link != nullptr ? link - 4 : ::nfs::Opaque(
                                             static_cast<unsigned char*>(
                                                 nullptr));
        Slot<Unload75a5e0SlotFn>(object, 0x8)(object);
        if (At<unsigned>(object, 0xc) != 0) {
            void* const next = At<void*>(object, 0x4);
            void* const prev = At<void*>(object, 0x8);
            At<void*>(prev, 0x0) = next;
            At<void*>(next, 0x4) = prev;
        }
        At<unsigned>(object, 0xc) = 0;
        if (At<unsigned>(object, 0x10) != 0) {
            void* const node = object + 4;
            void* const list =
                ::nfs::Named<Unload75a5e0ListFn>(&::nfs::world::GetAutoParameterAccessors_7585b0)();
            void* const tail = At<void*>(list, 0x4);
            At<void*>(tail, 0x0) = node;
            At<void*>(list, 0x4) = node;
            At<void*>(node, 0x4) = tail;
            At<void*>(node, 0x0) = list;
        }
    }
}

}  // namespace nfs::world

namespace nfs::world {
// 0x0075C1E0, 74 bytes. ParameterMapLayer::~ParameterMapLayer: unloads
// the layer (0x0075A5E0, thiscall) and destroys the member at +0x20
// (0x0074C8C0, thiscall). The EH frame only unwinds. thiscall with no
// stack words, `ret`.
using Destroy75c1e0Fn = void NFS_THISCALL(void* self);

void NFS_THISCALL Destroy_75c1e0(void* self) {
    ::nfs::Named<Destroy75c1e0Fn>(&::nfs::world::Unload_75a5e0)(self);
    reinterpret_cast<containers::IntrusiveObjectList*>(
        static_cast<unsigned char*>(self) + 0x20)->Clear();
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0075a5e0, nfs::world::Unload_75a5e0);
NFS_DIAGNOSTIC_CODE(0x0075a5e0, nfs::world::Unload_75a5e0);
NFS_BIND_CODE(0x0075c1e0, nfs::world::Destroy_75c1e0);
NFS_DIAGNOSTIC_CODE(0x0075c1e0, nfs::world::Destroy_75c1e0);
