#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/audio/streams/sfxobj_nisstream.h"
#include "game/audio/banks/sound_selection.h"
#include "game/audio/streams/sound_stream_channel.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/mixer/nfsmixmap.h"
#include "game/audio/legacy/class_0089983c.h"
#include "game/audio/legacy/sfxobj_collision.h"
#include "game/audio/legacy/class_00898614.h"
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


// Destroy, Enter, Release, Request and others, zEAXSound2.obj.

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

}  // namespace nfs::audio

namespace nfs::audio {
namespace {
using PlainFn = void NFS_THISCALL(void* self);

}  // namespace

// 0x004E6150, 71 bytes. Destructor: +0x44 cleared, own vtable 0x00898614,
// the chains cleared (0x004D9250, thiscall, bare `ret`), base vtable
// 0x008967FC. The one caller (0x004EBCD8) does not read eax. The MSVC
// exception frame only unwinds and is not reproduced. thiscall, bare
// `ret`.
void NFS_THISCALL Destroy_4e6150(void* self) {
    auto* const obj = static_cast<::nfs::audio::Class_00898614*>(self);
    obj->field_44 = 0u;
    obj->field_0 = NFS_AT(rdata_008985D0, 0x44);
    ::nfs::Named<PlainFn>(&::nfs::audio::Clear_4d9250)(self);
    obj->field_0 = NFS_AT(soundObjectBaseDispatch);
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004E6BC0, 60 bytes. Releases the two parts: the object at +0x30 is
// deleted through its vtable slot 0 with 1 and the field cleared; the
// Csis handle block at +0x38 has its class released when the class word
// is set (0x00831782, thiscall on that word, bare `ret`), is freed
// (0x00831682, cdecl) and the field cleared. +0x2C is zeroed last.
// Thiscall, bare `ret` (vtable 0x00899664 slot 48).
using Release4e6bc0DeleteFn = void NFS_THISCALL(void* self, int flags);
using Release4e6bc0ClassFn = int NFS_THISCALL (void* self);
using Release4e6bc0FreeFn = int (void* block);

void NFS_THISCALL Release_4e6bc0(void* self) {
    auto* const sfxobj_collision = static_cast<::nfs::audio::SFXObj_Collision*>(self);
    void* const part = sfxobj_collision->field_30;
    if (part != nullptr) {
        Slot<Release4e6bc0DeleteFn>(part, 0x0)(part, 1);
        sfxobj_collision->field_30 = nullptr;
    }
    void* const handle = At<void*>(self, 0x38);
    if (handle != nullptr) {
        void* const klass = At<void*>(handle, 0x0);
        if (klass != nullptr) {
            ::nfs::Named<::nfs::audio::Guarded_831782Fn>(&::nfs::audio::Guarded_831782)(klass);
        }
        ::nfs::Named<::nfs::audio::RegisterUnderMutexFn>(&::nfs::audio::RegisterUnderMutex)(handle);
        At<void*>(self, 0x38) = nullptr;
    }
    At<int>(self, 0x2c) = 0;
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {// 0x00831782: destructor under the CRT lock, thiscall, bare `ret`.
using LockedDestroyFn = void* NFS_THISCALL(void* object);
// 0x00831682: the locked free, cdecl.
using LockedFreeFn = int(void* block);

}  // namespace

// 0x004E6D00, 75 bytes. Release the block at +0x28 as 0x004DCD00 does
// (field cleared on the join), then call slots +0x38, +0x3C and +0x40 of
// the object at +0x2C with 0 each (thiscall, one stack word: no
// `add esp` follows). thiscall, bare `ret`.
using Stop4e6d00Fn = void NFS_THISCALL(void* self, int value);

void NFS_THISCALL Stop_4e6d00(void* self) {
    auto* const obj = static_cast<::nfs::audio::Class_0089983C*>(self);
    void* const held = At<void*>(self, 0x28);
    if (held != nullptr) {
        if (At<void*>(held, 0) != nullptr) {
            ::nfs::CodeAt<LockedDestroyFn>(0x00831782u)(At<void*>(held, 0));
        }
        ::nfs::Named<::nfs::audio::RegisterUnderMutexFn>(&::nfs::audio::RegisterUnderMutex)(held);
    }
    At<void*>(self, 0x28) = nullptr;
    void* object = obj->field_2c;
    Slot<Stop4e6d00Fn>(object, 0x38)(object, 0);
    object = obj->field_2c;
    Slot<Stop4e6d00Fn>(object, 0x3c)(object, 0);
    object = obj->field_2c;
    Slot<Stop4e6d00Fn>(object, 0x40)(object, 0);
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x004E87D0, 63 bytes. Requests an asset: the 16-byte description that
// +0x8 points to, in the record held at 0x009142A4 (or, when that is
// null, in the one at +0xF8 of the object at +0x18), goes by value, with 10,
// 4, -1 and 1, to 0x004E52C0 (thiscall on this object, `ret 0x20`).
// Thiscall, bare `ret` (vtable 0x00899200 slot 104).
struct Asset4e87d0 {
    unsigned words[4];
};
using Request4e87d0Fn = void NFS_THISCALL(void* self, Asset4e87d0 asset,
                                          int kind, int slot, int index,
                                          int flag);


}  // namespace nfs::audio

namespace nfs::audio {
namespace {using ThisFn_4e9b20 = void NFS_THISCALL(void* self);

}  // namespace

// 0x004E9B20, 16 bytes. Sets up the state arrays (0x004E9AB0) and
// connects the mix map (0x004E9960, tail jump). Thiscall, `ret`.
void NFS_THISCALL Setup_4e9b20(void* self) {
    NFSMixMap::InitializeStateChannels(static_cast<NFSMixMap*>(self));
    NFSMixMap::ResolveWorkingInputs(static_cast<NFSMixMap*>(self));
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004e6150, nfs::audio::Destroy_4e6150);
NFS_DIAGNOSTIC_CODE(0x004e6150, nfs::audio::Destroy_4e6150);
NFS_BIND_CODE(0x004e6bc0, nfs::audio::Release_4e6bc0);
NFS_DIAGNOSTIC_CODE(0x004e6bc0, nfs::audio::Release_4e6bc0);
NFS_BIND_CODE(0x004e6d00, nfs::audio::Stop_4e6d00);
NFS_DIAGNOSTIC_CODE(0x004e6d00, nfs::audio::Stop_4e6d00);
NFS_BIND_CODE(0x004e9b20, nfs::audio::Setup_4e9b20);
NFS_DIAGNOSTIC_CODE(0x004e9b20, nfs::audio::Setup_4e9b20);
