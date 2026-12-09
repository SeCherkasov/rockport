#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/audio/original_data/misc_sound_name.h"
#include "game/audio/state/sound_dispatch_tables.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/audio/banks/aems_manager.h"
#include "game/audio/connections/heli_sound_connection.h"
#include "game/memory/runtime_memory.h"
#include "game/file/async/file_sync.h"
#include "game/world/streaming/streamed_member_registry.h"
#include "game/audio/vehicle/eax_car.h"
#include "game/audio/vehicle/carsfx_trafficwoosh.h"
#include "game/audio/music/music_playback.h"
#include "game/math/sampling/average.h"
#include "game/thread/system_mutex.h"
#include "game/thread/timers.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/message/events/hermes_handler.h"
#include "game/audio/legacy/class_00896fa8.h"
#include "game/audio/legacy/class_00899ac0.h"
#include "game/audio/legacy/sfxobj_collision.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"
#include "game/audio/legacy/audiomem.h"
#include "game/memory/legacy/memory.h"

namespace nfs::audio {
int NFS_THISCALL Guarded_831782(void* self);
using Guarded_831782Fn = int NFS_THISCALL (void* self);
}  // namespace nfs::audio

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::audio {
int RegisterUnderMutex(void* fn);
void STREAM_kill(void* handle);
}  // namespace nfs::audio
namespace nfs::math {
}  // namespace nfs::math
namespace nfs::stl {
}  // namespace nfs::stl
namespace nfs::world {
}  // namespace nfs::world



// Construct, CreateCar and sound-object destruction.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
using CdeclOneFn = void (void* argument);

}  // namespace


}  // namespace nfs::audio

namespace nfs::audio {
namespace {
void* Field(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

using PlainFn = void NFS_THISCALL(void* self);
// 0x004EB610 answers in eax; the named seats drop it.
using Plain4eb610Fn = void* NFS_THISCALL(void* self);

}  // namespace



}  // namespace nfs::audio

namespace nfs::audio {
namespace {
// Attrib::Instance::~Instance (0x0045A430), thiscall, bare `ret`.

}  // namespace


}  // namespace nfs::audio

namespace nfs::audio {
// 0x004B9BB0, 91 bytes. Constructor over the EAXCar base (0x004EB610,
// thiscall): vtable 0x00896FA8, the callback 0x004AFA70 is registered
// (0x0072CC80, cdecl, with 0x40000) and byte +0x124 cleared. Thiscall, bare
// `ret`, answers `this`.
void* NFS_THISCALL Construct_4b9bb0(void* self) {
    auto* const object = static_cast<::nfs::audio::Class_00896FA8*>(self);
    static_cast<EaxCar*>(self)->Initialize();
    At<unsigned>(self, 0x0) = NFS_AT(rdata_00896FA8);
    ::nfs::world::StreamedMemberRegistry::Retain(
        reinterpret_cast<void*>(CodeAddress(0x004afa70u)), reinterpret_cast<void*>(0x40000u));
    object->field_124 = 0;
    return self;
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004B9C30, 87 bytes. Its destructor: vtable 0x00896FA8, the callback
// 0x004AFA70 is unregistered (0x0072E030, cdecl) and the base destructor
// 0x004EB720 (thiscall) runs. Thiscall, bare `ret`.
void NFS_THISCALL Destroy_4b9c30(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_00896FA8);
    ::nfs::world::StreamedMemberRegistry::ReleaseReference(
        reinterpret_cast<void*>(CodeAddress(0x004afa70u)));
    static_cast<EaxCar*>(self)->Destroy();
}

}  // namespace nfs::audio

namespace nfs::audio {

// 0x004C7F30, 96 bytes. Destroys a stream handle whose block carries the
// tag 'STRM' (0x4D525453): the stream is killed (STREAM_kill 0x004C48C0,
// cdecl), then while its state (+0x44) is 1 the thread services
// (0x007EC59C) and yields (THREAD_yield 0x007EC298, cdecl, zero). The tag
// is cleared, the mutex at +0x4 destroyed (0x007EC1B2, thiscall) and the
// event at +0x17C, when present, released (0x007ECECC, cdecl, with 100).
// A null handle or another tag does nothing. Cdecl.
using YieldFn = unsigned (int);
using ReleaseEventFn = int (void* event, unsigned);
void Destroy_4c7f30(void** handle) {
    if (handle == nullptr) {
        return;
    }
    void* const block = *handle;
    if (At<unsigned>(block, 0x0) != 0x4d525453u) {
        return;
    }
    ::nfs::Named<CdeclOneFn>(&::nfs::audio::STREAM_kill)(handle);
    while (At<int>(block, 0x44) == 1) {
        ::nfs::thread::ServiceTimers();
        ::nfs::CodeAt<YieldFn>(0x007ec298u)(0);
    }
    At<unsigned>(block, 0x0) = 0;
    ::nfs::thread::SystemMutex::Destroy(Field(block, 0x4));
    void* const event = At<void*>(block, 0x17c);
    if (event != nullptr) {
        ::nfs::file::FileSync::Close(static_cast<::nfs::file::FileHandleRecord*>(event), 0x64u);
    }
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004CA150, 68 bytes. Destructor: the attribute instance at +0x7C is
// destroyed (0x0045A430, thiscall), then the base (0x004C6F10). Thiscall,
// bare `ret`.
void NFS_THISCALL Destroy_4ca150(void* self) {
    ::nfs::attrib::HandleRelease(
       reinterpret_cast<::nfs::attrib::CollectionHandle*>(Field(self, 0x7c)));
    UnregisterHeliSoundState(self);
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004F5360, 151 bytes. Constructor: the halfword +0x1C, the words
// +0x18/+0x14/+0xC/+0x10/+0x4 and the byte +0x8 are cleared, so are the
// globals 0x009142D8/0x009142DC; vtable 0x00899320 goes in, and +0x34
// takes the answer of posting (0x004EB060, cdecl, four words) this, the
// handler 0x004EBD90, the hash of 0x00894B1C (stringhash32 0x005CC240,
// cdecl) and 0 -- the last two are what MSVC built as an eight-byte value
// on the stack at 0x004F53A5. +0x24..+0x30 are cleared. Answers this.
// Thiscall, no stack words, bare `ret`; FuncInfo 0x008CF6C8.
using Hash4f5360Fn = unsigned(const char* text);
using Post4f5360Fn = unsigned(void* second, unsigned first, unsigned target,
                              unsigned sender);

void* NFS_THISCALL Construct_4f5360(void* self) {
    At<unsigned short>(self, 0x1c) = 0;
    At<unsigned>(self, 0x18) = 0u;
    At<unsigned>(self, 0x14) = 0u;
    At<unsigned>(self, 0xc) = 0u;
    At<unsigned>(self, 0x10) = 0u;
    At<unsigned>(self, 0x4) = 0u;
    At<unsigned char>(self, 0x8) = 0;
    Global<unsigned>(NFS_AT(bss_009142D8)) = 0u;
    Global<unsigned>(NFS_AT(bss_009142DC)) = 0u;
    At<unsigned>(self, 0x0) = ::nfs::audio::kAudioEventClientDispatch.Address();
    const unsigned hash = ::nfs::Named<Hash4f5360Fn>(&::nfs::HashString)(
        reinterpret_cast<const char*>(NFS_AT(miscSoundName)));
    At<unsigned>(self, 0x34) = ::nfs::CodeAt<Post4f5360Fn>(0x004eb060u)(
        self, CodeAddress(0x004ebd90u), hash, 0u);
    At<unsigned>(self, 0x24) = 0u;
    At<unsigned>(self, 0x28) = 0u;
    At<unsigned>(self, 0x2c) = 0u;
    At<unsigned>(self, 0x30) = 0u;
    return self;
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004F55B0, 167 bytes. Constructor: the same opening as Construct_4f5360
// (halfword +0x1C, words +0x18/+0x14/+0xC/+0x10/+0x4, byte +0x8, globals
// 0x009142D8/0x009142DC cleared), then +0x24 cleared and vtable 0x00899388;
// the line at +0x3C (0x004B0280) and the tables at +0x7C (0x004BA280) are
// built (thiscall), the average at +0x100 gets capacity 3 (0x0065C540,
// thiscall, `ret 0x4`), and +0x38, +0x34, the bytes +0x28/+0x78, +0x68,
// +0x2C, +0x30, +0xF8 and +0x58 are cleared. Answers this. Thiscall, no
// stack words, bare `ret`; FuncInfo 0x008CF754.


}  // namespace nfs::audio

namespace nfs::audio {
// 0x004F6B10: music teardown precedes the unchanged asset-reference tail.
void NFS_THISCALL DestroyMusicPlayback(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_00899664, 0x2bc);
    MusicPlayback::Shutdown();
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008983E8);
    ::nfs::audio::AemsManager::Global()->pending.RemoveAssetReferences(self);
    At<unsigned>(self, 0x0) = NFS_AT(soundObjectBaseDispatch);
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {
// 0x004CA430, thiscall, `ret 0x4`: the asset queue 0x00912328 drops its
// reference to the key.

// Shared tail of the asset-owning destructors: the asset base vtable
// 0x008983E8, the queue's reference dropped, the root vtable 0x008967FC.
inline void RetireAsset_4f5660(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008983E8);
    ::nfs::audio::AemsManager::Global()->pending.RemoveAssetReferences(self);
    At<unsigned>(self, 0x0) = NFS_AT(soundObjectBaseDispatch);
}

// Locked destruction and free boundaries used by the Csis fields below.
using LockedDestroyFn = void* NFS_THISCALL(void* object);
using LockedFreeFn = int(void* block);

// A Csis block held in a field: when set, its first word's object is
// destroyed under the lock when set, then the block freed under the lock.
inline void FreeLockedField_4f5bc0(void* self, unsigned offset) {
    void* const held = At<void*>(self, offset);
    if (held == nullptr) {
        return;
    }
    if (At<void*>(held, 0x0) != nullptr) {
        ::nfs::CodeAt<LockedDestroyFn>(0x00831782u)(At<void*>(held, 0x0));
    }
    ::nfs::Named<LockedFreeFn>(&::nfs::audio::RegisterUnderMutex)(held);
}

}  // namespace

// 0x004F5BC0, 146 bytes. Destructor: vtable 0x00899500, the Csis blocks at
// +0x28 and +0x30 destroyed and freed under the lock (the fields are left
// as they are), then the asset tail. FuncInfo 0x008CF8A0, no try blocks.
// Thiscall, `ret`.
void NFS_THISCALL Destroy_4f5bc0(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_00899500);
    FreeLockedField_4f5bc0(self, 0x28);
    FreeLockedField_4f5bc0(self, 0x30);
    RetireAsset_4f5660(self);
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace



}  // namespace nfs::audio

namespace nfs::audio {
}  // namespace nfs::audio

namespace nfs::audio {

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004F6290, 141 bytes. Destructor: vtable 0x00899704 goes back in; the
// object at +0x30 is deleted through its slot 0 with 1 and the field
// cleared; the Csis handle at +0x38, when present, has its inner object
// released (0x00831782, thiscall on [handle]) when that is set, is freed
// (0x00831682, cdecl) and the field cleared; +0x2C is cleared, the base
// vtable 0x008983E8 goes in, the asset queue at 0x00912328 drops its
// reference to this (0x004CA430, thiscall, `ret 0x4`) and the root vtable
// 0x008967FC ends it. Thiscall, bare `ret`; FuncInfo 0x008CF9D4.
using Delete4f6290Fn = void* NFS_THISCALL(void* self, unsigned flags);
using Release4f6290Fn = int NFS_THISCALL(void* self);
using Free4f6290Fn = int(void* block);

void NFS_THISCALL Destroy_4f6290(void* self) {
    auto* const sfxobj_collision = static_cast<::nfs::audio::SFXObj_Collision*>(self);
    At<unsigned>(self, 0x0) = NFS_AT(rdata_00899664, 0xa0);
    void* const owned = sfxobj_collision->field_30;
    if (owned != nullptr) {
        Slot<Delete4f6290Fn>(owned, 0x0)(owned, 1u);
        sfxobj_collision->field_30 = nullptr;
    }
    void** const handle = At<void**>(self, 0x38);
    if (handle != nullptr) {
        if (handle[0] != nullptr) {
            ::nfs::Named<::nfs::audio::Guarded_831782Fn>(&::nfs::audio::Guarded_831782)(handle[0]);
        }
        ::nfs::Named<Free4f6290Fn>(&::nfs::audio::RegisterUnderMutex)(handle);
        At<void*>(self, 0x38) = nullptr;
    }
    At<unsigned>(self, 0x2c) = 0u;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008983E8);
    ::nfs::audio::AemsManager::Global()->pending.RemoveAssetReferences(self);
    At<unsigned>(self, 0x0) = NFS_AT(soundObjectBaseDispatch);
}

}  // namespace nfs::audio


namespace nfs::audio {
}  // namespace nfs::audio

namespace nfs::audio {

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004F7600, 146 bytes. Constructor (aligned frame, locals only): halfword
// +0x1C, +0x18, +0x14, +0xC, +0x10, +0x4 and byte +0x8 cleared, the globals
// 0x009142D8/0x009142DC cleared, +0x24 and +0x28 cleared, +0x2C = -10.0f
// (0xC1200000), vtable 0x00899AC0, the world reference at +0x60 built with
// null (0x00786940, thiscall, `ret 0x4`), then +0x30, +0x40, +0x44, +0x48,
// +0x50, +0x54, +0x58 cleared. FuncInfo 0x008CFCF8, no try blocks.
// Thiscall, `ret`, eax = this.
void* NFS_THISCALL Construct_4f7600(void* self) {
    auto* const object = static_cast<::nfs::audio::Class_00899AC0*>(self);
    object->field_1c = 0;
    object->field_18 = 0;
    object->field_14 = 0;
    object->field_c = 0;
    object->field_10 = 0;
    object->field_4 = 0;
    object->field_8 = 0;
    Global<unsigned>(NFS_AT(bss_009142D8)) = 0;
    Global<unsigned>(NFS_AT(bss_009142DC)) = 0;
    object->field_24 = 0;
    object->field_28 = 0;
    object->field_2c = -10.0f;
    object->field_0 = NFS_AT(rdata_00899664, 0x45c);
    object->connection.InitializeDirect(0);
    At<unsigned>(self, 0x30) = 0;
    object->field_40 = 0;
    object->field_44 = 0;
    object->field_48 = 0;
    object->field_50 = 0;
    object->field_54 = 0;
    object->field_58 = 0;
    return self;
}

void Class_00899AC0::Destroy() {
    static_cast<volatile Class_00899AC0*>(this)->field_0 =
        NFS_AT(rdata_00899664, 0x45c);
    // 0x4F76C6 arms base destruction before releasing the world reference.
    platform::RunWithRuntimeCleanup(
        [](void* self) { static_cast<Class_00899AC0*>(self)->connection.Destroy(); },
        [](void* self) { static_cast<TrafficWooshSound*>(self)->Destroy(); },
        this);
}

namespace {
__attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL DestroyConnectedTrafficSound(Class_00899AC0* sound) {
    sound->Destroy();
}

__attribute__((naked, noipa))
Class_00899AC0* NFS_THISCALL DeleteConnectedTrafficSound(Class_00899AC0*, unsigned) {
    asm volatile(
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "movl %%ecx,%%esi\n\tcall %P[destroy]\n\ttestb $1,8(%%esp)\n\tjz 1f\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl $%c[pool],%%ecx\n\tcall %P[release]\n\t.cfi_adjust_cfa_offset -4\n\t"
        "1: movl %%esi,%%eax\n\tpopl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 6\n\tret $4"
        : : [destroy] "i"(&DestroyConnectedTrafficSound),
            [pool] "i"(::nfs::audio::kPool), [release] "i"(&AudioFree)
        : "memory", "cc");
}
}  // namespace

}  // namespace nfs::audio

NFS_BIND_CODE(0x004b9bb0, nfs::audio::Construct_4b9bb0);
NFS_DIAGNOSTIC_CODE(0x004b9bb0, nfs::audio::Construct_4b9bb0);
NFS_BIND_CODE(0x004b9c30, nfs::audio::Destroy_4b9c30);
NFS_DIAGNOSTIC_CODE(0x004b9c30, nfs::audio::Destroy_4b9c30);
NFS_BIND_CODE(0x004c7f30, nfs::audio::Destroy_4c7f30);
NFS_DIAGNOSTIC_CODE(0x004c7f30, nfs::audio::Destroy_4c7f30);
NFS_BIND_CODE(0x004ca150, nfs::audio::Destroy_4ca150);
NFS_DIAGNOSTIC_CODE(0x004ca150, nfs::audio::Destroy_4ca150);
NFS_BIND_CODE(0x004f5360, nfs::audio::Construct_4f5360);
NFS_DIAGNOSTIC_CODE(0x004f5360, nfs::audio::Construct_4f5360);
NFS_BIND_CODE(0x004f6b10,
            nfs::audio::DestroyMusicPlayback);
NFS_DIAGNOSTIC_CODE(0x004f6b10,
            nfs::audio::DestroyMusicPlayback);
NFS_BIND_CODE(0x004f5bc0, nfs::audio::Destroy_4f5bc0);
NFS_DIAGNOSTIC_CODE(0x004f5bc0, nfs::audio::Destroy_4f5bc0);
NFS_BIND_CODE(0x004f6290, nfs::audio::Destroy_4f6290);
NFS_DIAGNOSTIC_CODE(0x004f6290, nfs::audio::Destroy_4f6290);
NFS_BIND_CODE(0x004f7600, nfs::audio::Construct_4f7600);
NFS_DIAGNOSTIC_CODE(0x004f7600, nfs::audio::Construct_4f7600);
NFS_BIND_CODE(0x004f8f20, nfs::audio::DeleteConnectedTrafficSound);
NFS_DIAGNOSTIC_CODE(0x004f8f20, nfs::audio::DeleteConnectedTrafficSound);
