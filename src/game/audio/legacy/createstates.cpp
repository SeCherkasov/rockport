#include "game/audio/legacy/cstate_base.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/audio/legacy/class_00898740.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void* NFS_THISCALL CSTATEMGR_Base_CreateState(void* self, unsigned wanted, unsigned unused);
}  // namespace nfs::audio



// CreateStates, zEAXSound2.obj.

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

}  // namespace

// 0x004F3350, 90 bytes. Builds four states of kind 0x20081 (0x004E5970,
// thiscall `ret 0x8`, with 0 first), sets each one up with the same kind
// through its slot +0x4, and gives each the sound controls whose bit
// falls in 0xC0 of the low byte -- 6 and 7 (0x004EB8E0, thiscall
// `ret 0x4`). Then +0x18 is set. The stack word is never read.
// Thiscall, `ret 0x4`.
using States4f3350CreateFn = void* NFS_THISCALL(void* self, unsigned index,
                                                unsigned kind);
using States4f3350SetupFn = void NFS_THISCALL(void* self, unsigned kind);

void NFS_THISCALL CreateStates_4f3350(void* self, unsigned unused) {
    auto* const obj = static_cast<::nfs::audio::Class_00898740*>(self);
    static_cast<void>(unused);
    for (int round = 4; round != 0; --round) {
        void* const state =
            ::nfs::Named<States4f3350CreateFn>(&::nfs::audio::CSTATEMGR_Base_CreateState)(self, 0u, 0x20081u);
        Slot<States4f3350SetupFn>(state, 0x4)(state, 0x20081u);
        for (unsigned slot = 0; slot < 0x20; ++slot) {
            if (((1u << slot) & 0xc0u) != 0) {
                CSTATE_Base::AddControl(static_cast<CSTATE_Base*>(state), static_cast<int>(slot));
            }
        }
    }
    obj->field_18 = 1;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004f3350, nfs::audio::CreateStates_4f3350);
NFS_DIAGNOSTIC_CODE(0x004f3350, nfs::audio::CreateStates_4f3350);
