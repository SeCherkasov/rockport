#include "game/audio/device/sound_callback_registry.h"
#include "game/audio/device/sound_effect_box.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/attrib/instances/attrib.h"
#include "game/audio/legacy/class_00898cd8.h"
#include "game/audio/music/music_playback.h"
#include "game/audio/vehicle/carsfx_windnoise.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::audio {
void* Slot_6ff2d0(int index);
}  // namespace nfs::audio
namespace nfs::frontend {
void NFS_THISCALL Hermes_Message_Deliver(void* self);
}  // namespace nfs::frontend
namespace nfs::time {
}  // namespace nfs::time



// Announce, Restart, Start, Toggle and others, zEAXSound2.obj.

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

// Shared by 0x004D91D0 and 0x004D9450: every node of the two lists at
// +0x20 and +0x24 (linked through +0x4) gets `dt` through its slot +0x24
// and then its slot +0x30, both thiscall. The float travels as its word,
// the way the original pushes it (`push ebx` at 0x004D9212).
using Update4d91d0StepFn = void NFS_THISCALL(void* node, unsigned dt);
using Update4d91d0PlainFn = void NFS_THISCALL(void* node);
using Update4d91d0PausedFn = bool();

static void StepLists_4d91d0(void* self, unsigned dt) {
    for (void* node = At<void*>(self, 0x20); node != nullptr;
         node = At<void*>(node, 0x4)) {
        Slot<Update4d91d0StepFn>(node, 0x24)(node, dt);
        Slot<Update4d91d0PlainFn>(node, 0x30)(node);
    }
    for (void* node = At<void*>(self, 0x24); node != nullptr;
         node = At<void*>(node, 0x4)) {
        Slot<Update4d91d0StepFn>(node, 0x24)(node, dt);
        Slot<Update4d91d0PlainFn>(node, 0x30)(node);
    }
}

// Unless g_EAXIsPaused (0x004AE8B0, cdecl), +0x3C accumulates `dt` (one
// `fadd`, one `fstp`) and +0x40 takes the word of `dt` (a `mov`, never
// through the coprocessor); paused, +0x40 is 0.
static void Accumulate_4d91d0(void* self, float dt) {
    if (!::nfs::CodeAt<Update4d91d0PausedFn>(0x004ae8b0u)()) {
        unsigned word;
        __builtin_memcpy(&word, &dt, sizeof word);
        const float sum = dt + At<float>(self, 0x3c);
        ::nfs::StoreWord<unsigned>(self, 0x40, word);
        At<float>(self, 0x3c) = sum;
    } else {
        ::nfs::StoreWord<unsigned>(self, 0x40, 0u);
    }
}

// 0x004D91D0, 124 bytes. Sound object update: time accumulated as above;
// with the byte +0x38 set both child lists are stepped. Thiscall,
// `ret 0x4`.
void NFS_THISCALL Update_4d91d0(void* self, float dt) {
    Accumulate_4d91d0(self, dt);
    if (At<unsigned char>(self, 0x38) != 0) {
        unsigned word;
        __builtin_memcpy(&word, &dt, sizeof word);
        StepLists_4d91d0(self, word);
    }
}

// 0x004D9450, 128 bytes. The same update that also needs the byte +0x94
// of the owner at +0x1C before stepping the lists. Thiscall, `ret 0x4`.
void NFS_THISCALL Update_4d9450(void* self, float dt) {
    auto* const obj = static_cast<::nfs::audio::Class_00898CD8*>(self);
    Accumulate_4d91d0(self, dt);
    if (obj->field_38 != 0 &&
        At<unsigned char>(At<void*>(self, 0x1c), 0x94) != 0) {
        unsigned word;
        __builtin_memcpy(&word, &dt, sizeof word);
        StepLists_4d91d0(self, word);
    }
}

}  // namespace nfs::audio

namespace nfs::audio {

}  // namespace nfs::audio

namespace nfs::audio {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

}  // namespace nfs::audio

namespace nfs::audio {

}  // namespace nfs::audio

namespace nfs::audio {
using MusicStop4debc0Fn = int NFS_THISCALL (void* player);

// 0x004DEBC0, 107 bytes. Restarts the car's music track: with the byte
// +0x8 set, the car +0x28 flagged at +0x97 and +0x96, the game mode at
// [0x00911FA8]+0x70 neither 1 nor 8, and a player at 0x00914290, the
// player is marked (0x0081BAB9), stopped (0x0081D93A) and handed the
// track 0x00914260[car+0x98] (0x0081DA87). Thiscall, bare `ret`.
void NFS_THISCALL Restart_4debc0(void* self) {
    auto* const obj = static_cast<::nfs::audio::MusicPlayback*>(self);
    if (At<unsigned char>(self, 0x8u) == 0) {
        return;
    }
    void* const car = obj->soundController;
    if (At<unsigned char>(car, 0x97u) == 0) {
        return;
    }
    const int mode = At<int>(NFS_OBJ(bss_00911FA8, .field_00), 0x70u);
    if (mode == 1 || mode == 8 || At<unsigned char>(car, 0x96u) == 0 ||
        NFS_OBJ(bss_00914290) == nullptr) {
        return;
    }
    ::nfs::audio::SoundCallbackRegistry::Dispatch();
    ::nfs::audio::SoundEffectBox::Detach(
        NFS_OBJ(bss_00914290));
    const unsigned slot = At<unsigned>(obj->soundController, 0x98u);
    const unsigned track = *reinterpret_cast<const unsigned*>(
        ::nfs::OpaqueAt(NFS_AT(bss_00914260)) + slot * 4);
    ::nfs::audio::SoundEffectBox::Start(
        NFS_OBJ(bss_00914290), reinterpret_cast<void*>(track));
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004d91d0, nfs::audio::Update_4d91d0);
NFS_DIAGNOSTIC_CODE(0x004d91d0, nfs::audio::Update_4d91d0);
NFS_BIND_CODE(0x004d9450, nfs::audio::Update_4d9450);
NFS_DIAGNOSTIC_CODE(0x004d9450, nfs::audio::Update_4d9450);
NFS_BIND_CODE(0x004debc0, nfs::audio::Restart_4debc0);
NFS_DIAGNOSTIC_CODE(0x004debc0, nfs::audio::Restart_4debc0);
