#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/audio/nis/nis_audio_cues.h"
#include "game/audio/mixer/mixmap_callbacks.h"
#include "game/audio/device/sound_callback_registry.h"
#include "game/audio/effects/audio_system.h"
#include "game/audio/curves/interpolation_line.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/audio/legacy/class_00899ac0.h"
#include "game/audio/vehicle/eaxcar.h"
#include "game/audio/legacy/sfxobj_collision.h"
#include "game/audio/legacy/sfxobj_worldobject.h"
#include "game/audio/legacy/class_00898c28.h"
#include "game/audio/legacy/class_00897098.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int NFS_THISCALL Guarded_831782(void* self);;
using Guarded_831782Fn = int NFS_THISCALL(void* self);;
}  // namespace nfs::audio

namespace nfs::audio {
int RegisterUnderMutex(void* fn);
using RegisterUnderMutexFn = int (void* fn);
}  // namespace nfs::audio

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void NFS_THISCALL Clear_4d9250(void* self);
void* Slot_6ff2d0(int index);
}  // namespace nfs::audio



// ClearFlag, Destroy, Done, Drop and others, zEAXSound2.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace



}  // namespace nfs::audio

namespace nfs::audio {
namespace {// 0x00831782: destructor under the CRT lock, thiscall, bare `ret`.
using LockedDestroyFn = void* NFS_THISCALL(void* object);
// 0x00831682: the locked free, cdecl.
using LockedFreeFn = int(void* block);

// Release a block held at `offset` as the sound objects do: destroy what
// its first word points at (when set) and free the block.
inline void ReleaseHeld(void* held) {
    if (At<void*>(held, 0) != nullptr) {
        ::nfs::CodeAt<LockedDestroyFn>(0x00831782u)(At<void*>(held, 0));
    }
    ::nfs::Named<::nfs::audio::RegisterUnderMutexFn>(&::nfs::audio::RegisterUnderMutex)(held);
}

}  // namespace

// 0x004DCCC0, 51 bytes. Clear the word +0x8 of the object at +0xC, then
// release the block at +0x2C (when set) and clear the field. thiscall,
// bare `ret`.
void NFS_THISCALL Release_4dccc0(void* self) {
    At<unsigned>(At<void*>(self, 0xc), 0x8) = 0u;
    void* const held = At<void*>(self, 0x2c);
    if (held == nullptr) {
        return;
    }
    ReleaseHeld(held);
    At<void*>(self, 0x2c) = nullptr;
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}
using AnswerFn = void* NFS_THISCALL(void* self);

// The argument's slot +0x4 (thiscall, no stack words) answers a record
// whose first word carries a kind in bits 4..15.
inline unsigned KindOf(void* item) {
    void* const record = Slot<AnswerFn>(item, 0x4)(item);
    return (At<unsigned>(record, 0x0) >> 4) & 0xfffu;
}

}  // namespace

// 0x004DD4B0, 49 bytes. vtable 0x00899664 slot 44. Keep the argument by
// its kind (KindOf): 0 at +0x3C, 1 at +0x40. thiscall, `ret 0x4`.
void NFS_THISCALL Keep_4dd4b0(void* self, void* item) {
    auto* const sfxobj_collision = static_cast<::nfs::audio::SFXObj_Collision*>(self);
    const unsigned kind = KindOf(item);
    if (kind == 0u) {
        sfxobj_collision->field_3c = item;
    } else if (kind == 1u) {
        sfxobj_collision->field_40 = item;
    }
}

}  // namespace nfs::audio


namespace nfs::audio {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
using PointerFn = void NFS_THISCALL(void* self, void* pointer);

}  // namespace

// 0x004DE000, 44 bytes. vtable 0x00899664 slot 126. Release the block at
// +0x28 when set, then clear +0x28 and +0x30. thiscall, bare `ret`.
void NFS_THISCALL Release_4de000(void* self) {
    void* const held = At<void*>(self, 0x28);
    if (held != nullptr) {
        ReleaseHeld(held);
    }
    At<void*>(self, 0x28) = nullptr;
    At<unsigned>(self, 0x30) = 0u;
}

}  // namespace nfs::audio

namespace nfs::audio {

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004DF9B0, 23 bytes. Clears bit 0x400 of the word at +0x114 when set
// (the word is written only then). Thiscall, `ret`.
void NFS_THISCALL ClearFlag_4df9b0(void* self) {
    const unsigned flags = At<unsigned>(self, 0x114u);
    if ((flags & 0x400u) != 0u) {
        At<unsigned>(self, 0x114u) = flags & 0xfffffbffu;
    }
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {using WordFn = void NFS_THISCALL(void* self, unsigned word);

}  // namespace

// 0x004E0850, 45 bytes. Set the byte +0x28; when 0x00914340 is set, send
// 2 to the speech module 0 (0x006FF2D0, cdecl) through its slot +0x44
// (thiscall, one stack word), call 0x0081BAB9 (cdecl) and clear the
// byte. thiscall, bare `ret`.
using Done4e0850ModuleFn = void*(int index);

void NFS_THISCALL Done_4e0850(void* self) {
    At<unsigned char>(self, 0x28) = 1u;
    if (NisAudioCues().playbackReady == 0u) {
        return;
    }
    void* const module = ::nfs::Named<Done4e0850ModuleFn>(&::nfs::audio::Slot_6ff2d0)(0);
    Slot<WordFn>(module, 0x44)(module, 2u);
    ::nfs::audio::SoundCallbackRegistry::Dispatch();
    NisAudioCues().playbackReady = 0u;
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004E0D90, 61 bytes. Shuts the voice down: the device at +0x40 is told
// slot +0x38 with 0 and then (re-read) slot +0x40 with 0, both thiscall
// with one word; the Csis handle block at +0x28 has its class released
// when set (0x00831782, thiscall, bare `ret`) and is freed (0x00831682,
// cdecl); +0x28 is cleared either way. Thiscall, bare `ret` (vtable
// 0x00899664 slot 264).
using Shut4e0d90SlotFn = void NFS_THISCALL(void* self, int value);
using Shut4e0d90ClassFn = int NFS_THISCALL (void* self);
using Shut4e0d90FreeFn = int (void* block);

void NFS_THISCALL Shut_4e0d90(void* self) {
    auto* const sfxobj_worldobject = static_cast<::nfs::audio::SFXObj_WorldObject*>(self);
    void* device = sfxobj_worldobject->field_40;
    Slot<Shut4e0d90SlotFn>(device, 0x38)(device, 0);
    device = sfxobj_worldobject->field_40;
    Slot<Shut4e0d90SlotFn>(device, 0x40)(device, 0);
    void* const handle = sfxobj_worldobject->field_28;
    if (handle != nullptr) {
        void* const klass = At<void*>(handle, 0x0);
        if (klass != nullptr) {
            ::nfs::Named<::nfs::audio::Guarded_831782Fn>(&::nfs::audio::Guarded_831782)(klass);
        }
        ::nfs::Named<::nfs::audio::RegisterUnderMutexFn>(&::nfs::audio::RegisterUnderMutex)(handle);
    }
    sfxobj_worldobject->field_28 = nullptr;
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004E0F20, 43 bytes. vtable 0x00899664 slot 286. Set +0x3C of the
// object at +0x10 (when set) to 1, then hand this+0x40 to slot +0x38 and
// this+0x50 to slot +0x40 of the object at +0x30 (thiscall, one word each).
// thiscall, bare `ret`.
void NFS_THISCALL Flush_4e0f20(void* self) {
    auto* const obj = static_cast<::nfs::audio::Class_00899AC0*>(self);
    void* const callback = At<void*>(self, 0x10);
    if (callback != nullptr) {
        At<unsigned>(callback, 0x3c) = 1u;
    }
    unsigned char* const base = static_cast<unsigned char*>(self);
    void* const first = obj->field_30;
    Slot<PointerFn>(first, 0x38)(first, base + 0x40);
    void* const second = obj->field_30;
    Slot<PointerFn>(second, 0x40)(second, base + 0x50);
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004E2210, 22 bytes. Forwards both words to the emitter whose address
// is held at 0x00914408 (cdecl); eax is its answer. Stdcall, `ret 0x8`.
unsigned NFS_STDCALL Emit_4e2210(unsigned key, unsigned area) {
    return MixMapCallbacks::Slots().emitInput(key, reinterpret_cast<void*>(area));
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004E3E40, 89 bytes. Starts a state (NFSMixMap::CreateMainMapState's
// helper): +0x5C takes the second argument. Without a first argument the
// object's own slot +0x4 runs with the mixer at +0x4, +0x38, 1 and 0.
// With one, the next 0x60-byte entry is taken from the mixer's pool
// (base +0x60, cursor +0x1B8 advanced by 0x60), its +0x5C set as well,
// and its slot +0x4 runs with the mixer, +0x38, 1 and the argument.
// Thiscall, `ret 0x8`.
using Start4e3e40RunFn = void NFS_THISCALL(void* self, void* mixer,
                                           unsigned data, unsigned one,
                                           unsigned argument);

void NFS_THISCALL StartState_4e3e40(void* self, unsigned argument,
                                    unsigned value) {
    At<unsigned>(self, 0x5c) = value;
    if (argument == 0) {
        Slot<Start4e3e40RunFn>(self, 0x4)(self, At<void*>(self, 0x4),
                                          At<unsigned>(self, 0x38), 1u, 0u);
        return;
    }
    unsigned char* const mixer = At<unsigned char*>(self, 0x4);
    const unsigned cursor = At<unsigned>(mixer, 0x1b8);
    unsigned char* const entry = At<unsigned char*>(mixer, 0x60) + cursor;
    At<unsigned>(mixer, 0x1b8) = cursor + 0x60;
    Start4e3e40RunFn* const run = Slot<Start4e3e40RunFn>(entry, 0x4);
    At<unsigned>(entry, 0x5c) = value;
    run(entry, At<void*>(self, 0x4), At<unsigned>(self, 0x38), 1u,
        argument);
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004E3F00, 85 bytes. Destructor body: vtable 0x00898BC4, the owned
// object at +0x28 deleted through its slot +0x0 (thiscall, `ret 0x4`,
// flag 1) and the field cleared, then the base vtable 0x008967FC. The EH
// frame only guards the delete. Thiscall, `ret`.
using Destroy4e3f00DeleteFn = void NFS_THISCALL(void* self, int flags);

void NFS_THISCALL Destroy_4e3f00(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_00898BBC, 0x8);
    void* const owned = At<void*>(self, 0x28);
    if (owned != nullptr) {
        Slot<Destroy4e3f00DeleteFn>(owned, 0x0)(owned, 1);
        At<void*>(self, 0x28) = nullptr;
    }
    At<unsigned>(self, 0x0) = NFS_AT(soundObjectBaseDispatch);
}

}  // namespace nfs::audio


namespace nfs::audio {
namespace {

}  // namespace

using Release4e5440Fn = void NFS_THISCALL(void* sound);
using BaseDestroy4e5440Fn = void NFS_THISCALL(void* self);

// 0x004E5440, 115 bytes. Destructor: the table 0x00898C28 goes in, a sound
// at +0x44 has its owner cleared (0x004AFEC0 with 0), is released through
// slot +0x4 and forgotten; then the base table 0x00898614 and its
// teardown (0x004D9250) run, and 0x008967FC is left. The EH frame only
// covers the base teardown. Thiscall, bare `ret`.
void NFS_THISCALL Destroy_4e5440(void* self) {
    auto* const obj = static_cast<Class_00898C28*>(self);
    obj->field_0 = NFS_AT(rdata_00898BBC, 0x6c);
    if (obj->field_44 != nullptr) {
        Class_00897098::SetReleaseListener(static_cast<Class_00897098*>(obj->field_44),
                                         nullptr);
        void* const sound = obj->field_44;
        Slot<Release4e5440Fn>(sound, 0x4u)(sound);
        obj->field_44 = nullptr;
    }
    obj->field_0 = NFS_AT(rdata_008985D0, 0x44);
    ::nfs::Named<BaseDestroy4e5440Fn>(&::nfs::audio::Clear_4d9250)(self);
    obj->field_0 = NFS_AT(soundObjectBaseDispatch);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004dccc0, nfs::audio::Release_4dccc0);
NFS_DIAGNOSTIC_CODE(0x004dccc0, nfs::audio::Release_4dccc0);
NFS_BIND_CODE(0x004dd4b0, nfs::audio::Keep_4dd4b0);
NFS_DIAGNOSTIC_CODE(0x004dd4b0, nfs::audio::Keep_4dd4b0);
NFS_BIND_CODE(0x004de000, nfs::audio::Release_4de000);
NFS_DIAGNOSTIC_CODE(0x004de000, nfs::audio::Release_4de000);
NFS_BIND_CODE(0x004df9b0, nfs::audio::ClearFlag_4df9b0);
NFS_DIAGNOSTIC_CODE(0x004df9b0, nfs::audio::ClearFlag_4df9b0);
NFS_BIND_CODE(0x004e0850, nfs::audio::Done_4e0850);
NFS_DIAGNOSTIC_CODE(0x004e0850, nfs::audio::Done_4e0850);
NFS_BIND_CODE(0x004e0d90, nfs::audio::Shut_4e0d90);
NFS_DIAGNOSTIC_CODE(0x004e0d90, nfs::audio::Shut_4e0d90);
NFS_BIND_CODE(0x004e0f20, nfs::audio::Flush_4e0f20);
NFS_DIAGNOSTIC_CODE(0x004e0f20, nfs::audio::Flush_4e0f20);
NFS_BIND_CODE(0x004e2210, nfs::audio::Emit_4e2210);
NFS_DIAGNOSTIC_CODE(0x004e2210, nfs::audio::Emit_4e2210);
NFS_BIND_CODE(0x004e3e40, nfs::audio::StartState_4e3e40);
NFS_DIAGNOSTIC_CODE(0x004e3e40, nfs::audio::StartState_4e3e40);
NFS_BIND_CODE(0x004e3f00, nfs::audio::Destroy_4e3f00);
NFS_DIAGNOSTIC_CODE(0x004e3f00, nfs::audio::Destroy_4e3f00);
NFS_BIND_CODE(0x004e5440, nfs::audio::Destroy_4e5440);
NFS_DIAGNOSTIC_CODE(0x004e5440, nfs::audio::Destroy_4e5440);
