#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/audio/legacy/class_00898d70.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void* NFS_THISCALL CSTATEMGR_Base_CreateState(void* self, unsigned wanted, unsigned unused);
}  // namespace nfs::audio
namespace nfs::sweep16 {
}  // namespace nfs::sweep16



// Construct, Open, zEAXSound2.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}
using WordFn = void NFS_THISCALL(void* self, unsigned word);

}  // namespace

// 0x004E62D0, 54 bytes. vtable 0x00898BBC slot 111. Twice: create state 0
// (0x004E5970, thiscall, `ret 0x8`, second word 0x184001) and open it with
// 0x184001 through its slot +0x4 (thiscall, one stack word); then set the
// byte +0x18. The argument is not read. thiscall, `ret 0x4`.
using Open4e62d0CreateFn = void* NFS_THISCALL(void* self, unsigned wanted,
                                              unsigned kind);

void NFS_THISCALL Open_4e62d0(void* self, unsigned unused) {
    auto* const obj = static_cast<::nfs::audio::Class_00898D70*>(self);
    static_cast<void>(unused);
    for (int pass = 2; pass != 0; --pass) {
        void* const state = ::nfs::Named<Open4e62d0CreateFn>(&::nfs::audio::CSTATEMGR_Base_CreateState)(
            self, 0u, 0x184001u);
        Slot<WordFn>(state, 0x4)(state, 0x184001u);
    }
    obj->field_18 = 1u;
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {

}  // namespace

}  // namespace nfs::audio

NFS_BIND_CODE(0x004e62d0, nfs::audio::Open_4e62d0);
NFS_DIAGNOSTIC_CODE(0x004e62d0, nfs::audio::Open_4e62d0);
