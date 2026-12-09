#include "platform/clock.h"
#include "game/video/playback/movie_memory_hooks.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/class_008c27a4.h"
#include "game/video/playback/av_player.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
bool NFS_THISCALL IsIdle_7f8464(void* self);
}  // namespace nfs::audio
namespace nfs::video {
void NFS_THISCALL Release_7f9a97(void* self);
}  // namespace nfs::video



// The movie player's audio/video object (the reference map calls the
// accessors RCMP::AV_PLAYER::*): the wrappers the frontend's MoviePlayer
// calls through the handle at +0x140, and two small pieces of the player's
// own objects.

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

}  // namespace

// 0x007F841A (audio/setfigure.cpp): thiscall, one word, `ret 0x4`; its
// answer in eax is passed on by the tail jump.
using Volume7f7c69Fn = int NFS_THISCALL(void* player, int volume);

// 0x007F7C69, 21 bytes. Sets the volume on the player held at +0x00:
// without one the answer is 0, otherwise the tail jump to 0x007F841A.
// Thiscall, one word, `ret 0x4`.
int NFS_THISCALL SetVolume_7f7c69(void* self, int volume) {
    auto* const avPlayer = static_cast<::nfs::video::AvPlayer*>(self);
    void* const player = avPlayer->soundReader;
    if (player == nullptr) {
        return 0;
    }
    return ::nfs::CodeAt<Volume7f7c69Fn>(0x007f841au)(player, volume);
}

// 0x008903E8, WINMM!timeGetTime (import slot, read and called).
using Clock7f8267Fn = unsigned NFS_STDCALL();

// 0x007F8267, 30 bytes (the database's 31 take in the lone `ret` at
// 0x007F8285). Constructor: the words at +0x08 and +0x0C cleared, the
// clock at +0x00 taken from timeGetTime, 0x1000 at +0x10; answers the
// object. Thiscall, no stack words, `ret`.
void* NFS_THISCALL Construct_7f8267(void* self) {
    At<unsigned>(self, 0x8) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 0x0) = ::nfs::platform::MultimediaTicks();
    At<unsigned>(self, 0x10) = 0x1000;
    return self;
}

// Slot 0x14 of the object at +0x18: thiscall, one word -- the caller
// 0x00525FB6 pushes one and does not clean up after the call.
using Slot7f9b09Fn = int NFS_THISCALL(void* object, unsigned value);

// 0x007F9B09, 12 bytes. Forwards its one word to slot 0x14 of the object at
// +0x18 (tail jump). Thiscall, one word.
int NFS_THISCALL Forward_7f9b09(void* self, unsigned value) {
    void* const object = At<void*>(self, 0x18);
    return Slot<Slot7f9b09Fn>(object, 0x14)(object, value);
}

// 0x007F9A97: thiscall, no stack words, bare `ret`.
using Release7f9bcdFn = void NFS_THISCALL(void* self);
// The free function held at 0x00909E58: cdecl, one word (`push esi` then
// `pop ecx`).
using Free7f9bcdFn = void(void* block);

// 0x007F9BCD, 38 bytes. Deleting destructor: the vtable 0x008C27A4 put
// back, the part at +0x18 released through 0x007F9A97, and with bit 0 of
// the flags the object handed to the free function at 0x00909E58. Answers
// the object. Thiscall, one word, `ret 0x4`.
void* NFS_THISCALL Destroy_7f9bcd(void* self, unsigned flags) {
    auto* const state = static_cast<::nfs::frontend::Class_008C27A4*>(self);
    state->field_0 = NFS_AT(rdata_008C279C, 0x8);
    ::nfs::Named<Release7f9bcdFn>(&::nfs::video::Release_7f9a97)(self);
    if ((flags & 0x1) != 0) {
        ::nfs::video::MovieReleaseHook<Free7f9bcdFn>()(self);
    }
    return self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007f7c69, nfs::frontend::SetVolume_7f7c69);
NFS_DIAGNOSTIC_CODE(0x007f7c69, nfs::frontend::SetVolume_7f7c69);
NFS_BIND_CODE(0x007f8267, nfs::frontend::Construct_7f8267);
NFS_DIAGNOSTIC_CODE(0x007f8267, nfs::frontend::Construct_7f8267);
NFS_BIND_CODE(0x007f9b09, nfs::frontend::Forward_7f9b09);
NFS_DIAGNOSTIC_CODE(0x007f9b09, nfs::frontend::Forward_7f9b09);
NFS_BIND_CODE(0x007f9bcd, nfs::frontend::Destroy_7f9bcd);
NFS_DIAGNOSTIC_CODE(0x007f9bcd, nfs::frontend::Destroy_7f9bcd);
