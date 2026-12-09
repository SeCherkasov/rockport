#include "game/memory/pools/pooled_list_nodes.h"
#include "core/field.h"
#include "game/render/particles/emitter.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// Emitter, zEcstasy.obj.

namespace nfs::render {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00507E90, 132 bytes. Emitter destructor: the pooled list at +0x80 is
// cleared (0x00506480, thiscall); a node at +0x88 is unlinked (+0x0 next,
// +0x4 previous), reread, handed back to its pool (0x00466440, cdecl) and
// the slot cleared; the list at +0x80 is then destroyed (0x00506440,
// thiscall). FuncInfo 0x008D0208, no try blocks. Thiscall, `ret`.
using Dtor507e90PlainFn = void NFS_THISCALL(void* self);

void Emitter::ReleaseResources() {
    Emitter* const emitter = this;
    void* const list = &emitter->field_80;
    CodeAt<Dtor507e90PlainFn>(0x00506480u)(list);
    unsigned char* const node = static_cast<unsigned char*>(emitter->field_88);
    if (node != nullptr) {
        unsigned char* const next = At<unsigned char*>(node, 0x0);
        unsigned char* const prev = At<unsigned char*>(node, 0x4);
        At<unsigned char*>(prev, 0x0) = next;
        At<unsigned char*>(next, 0x4) = prev;
        void* const again = emitter->field_88;
        if (again != nullptr) {
            ::nfs::memory::PooledListNodes::Release(again);
        }
        emitter->field_88 = nullptr;
    }
    CodeAt<Dtor507e90PlainFn>(0x00506440u)(list);
}

void NFS_THISCALL Destroy_507e90(void* self) {
    static_cast<Emitter*>(self)->ReleaseResources();
}

}  // namespace nfs::render

NFS_BIND_CODE(0x00507e90, nfs::render::Destroy_507e90);
NFS_DIAGNOSTIC_CODE(0x00507e90, nfs::render::Destroy_507e90);
