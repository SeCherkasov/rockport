#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/registry/audio_group_registry.h"
#include "game/audio/controllers/pathfinder_voice_table.h"
#include "game/audio/commands/sound_track_commands.h"
#include "game/audio/streams/sound_stream_channel.h"
#include "game/audio/streams/stream_manager.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/audio/legacy/class_00899388.h"
#include "game/audio/streams/sfxobj_nisstream.h"
#include "game/audio/music/sfxobj_pfeatrax.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void* DefaultValuePtr(unsigned);
}  // namespace nfs::attrib
namespace nfs::audio {
unsigned char g_EAXIsPaused();
void NFS_THISCALL DriveEffect_4e66b0(void* self, unsigned argument);
}  // namespace nfs::audio
namespace nfs::math {
}  // namespace nfs::math


// Construct, Facing, Progress, Switch and others, zEAXSound2.obj.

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

}  // namespace


// 0x004DF110, 175 bytes. Switches the stream state: +0x148 moves to +0x14C
// and becomes 2, all path events 0x0F000000 are cleared, the slot index
// +0x13C is reset to 0 and +0x2C set. When the stream 0x009121D8[index]
// exists in state 3 its path (+0x4C of the index's 0x74-byte record) is
// unpaused. +0x128 moves to +0x12C and takes `next`; +0x34 becomes 1,
// +0x118 1 and +0x119 0. Stream 1 of the manager [0x00911FA8]+0x80, when
// present, gets volume 0 with no fade. Thiscall, `ret 0x4`.
void NFS_THISCALL Switch_4df110(void* self, unsigned next) {
    auto* const sfxobj_pfeatrax = static_cast<::nfs::audio::SFXObj_PFEATrax*>(self);
    At<unsigned>(self, 0x14cu) = At<unsigned>(self, 0x148u);
    At<unsigned>(self, 0x148u) = 2;
    SoundTrackCommands::ClearEvents(0x0f000000u);
    At<unsigned>(self, 0x13cu) = 0;
    sfxobj_pfeatrax->field_2c = 1;
    const unsigned index = At<unsigned>(self, 0x13cu);
    void* const stream = pathfinder_voices::Slot(index);
    if (stream != nullptr && At<int>(stream, 0x38u) == 3) {
        AudioGroupRegistry::SetTracksPaused(
            At<unsigned>(self, index * 0x74 + 0x4c), 0);
    }
    At<unsigned>(self, 0x12cu) = At<unsigned>(self, 0x128u);
    At<unsigned>(self, 0x128u) = next;
    At<unsigned>(self, 0x34u) = 1;
    sfxobj_pfeatrax->field_118 = 1;
    sfxobj_pfeatrax->field_119 = 0;
    void* const found = static_cast<SoundStreamManager*>(
        At<void*>(NFS_OBJ(bss_00911FA8, .field_00), 0x80u))->Channel(1);
    if (found != nullptr) {
        reinterpret_cast<::nfs::audio::SoundStreamBuffer*>(static_cast<char*>(found) + 0x4)->SetVolume(0, 0);
    }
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

namespace nfs::sweep14 {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x004E5540. Field-initialiser: fourteen dwords cleared, then vtable, a
// counter set to 2, and six more dwords cleared -- order kept exactly as
// the original. Constructor-return convention: eax is `self`.
void* NFS_THISCALL Construct_4e5540(void* self) {
    At<unsigned>(self, 0x04) = 0;
    At<unsigned>(self, 0x08) = 0;
    At<unsigned>(self, 0x0c) = 0;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned>(self, 0x14) = 0;
    At<unsigned>(self, 0x20) = 0;
    At<unsigned>(self, 0x24) = 0;
    At<unsigned>(self, 0x2c) = 0;
    At<unsigned>(self, 0x30) = 0;
    At<unsigned>(self, 0x34) = 0;
    At<unsigned>(self, 0x3c) = 0;
    At<unsigned>(self, 0x40) = 0;
    At<unsigned>(self, 0x00) = NFS_AT(rdata_00898BBC, 0xc4);  // vtable
    At<unsigned>(self, 0x50) = 2;
    At<unsigned>(self, 0x54) = 0;
    At<unsigned>(self, 0x58) = 0;
    At<unsigned>(self, 0x60) = 0;
    At<unsigned>(self, 0x64) = 0;
    At<unsigned>(self, 0x68) = 0;
    At<unsigned>(self, 0x70) = 0;
    return self;
}

}  // namespace nfs::sweep14

namespace nfs::audio {
using Loop4cfd10AttributeFn = void* NFS_THISCALL(void* instance,
                                                 unsigned key,
                                                 unsigned index);
using Loop4cfd10DefaultFn = void*(unsigned size);

using ClosestCar4de250Fn = void*(const void* position);

using Normalize4e8490Fn = void(float* to, const void* from);

// 0x004E8490, 182 bytes. Woosh facing test against the closest player car
// to the object [+0x14]+0x34 (+0x40); none answers 1. The direction +0x50
// is normalized (0x0045F490) into a 16-byte aligned local and dotted with
// the car's +0x10..+0x18 wide, y and z first and x last. With |dot| below
// 0.2 (`test ah,5` with `jp`, so NaN fails) the block +0xC gets 0x7FFF at
// +0x18 and the answer is the word of attribute 0x7E744600 of the
// object's instance +0x200 (default area otherwise); failing it the level
// is 0 and the answer 8. Thiscall, bare `ret`.
unsigned NFS_THISCALL Facing_4e8490(void* self) {
    void* const car = ::nfs::CodeAt<ClosestCar4de250Fn>(0x004ba5c0u)(
        static_cast<char*>(At<void*>(At<void*>(self, 0x14u), 0x34u)) +
        0x40);
    if (car == nullptr) {
        return 1;
    }
    alignas(16) float direction[4];
    ::nfs::CodeAt<Normalize4e8490Fn>(0x0045f490u)(
        direction, static_cast<char*>(self) + 0x50);
    const long double dot =
        static_cast<long double>(direction[1]) * At<float>(car, 0x14u) +
        static_cast<long double>(direction[2]) * At<float>(car, 0x18u) +
        static_cast<long double>(direction[0]) * At<float>(car, 0x10u);
    if (__builtin_fabsl(dot) < NFS_OBJ(sharedDoubleOneFifth)) {
        At<unsigned>(At<void*>(self, 0xcu), 0x18u) = 0x7fff;
        void* const object = At<void*>(At<void*>(self, 0x14u), 0x34u);
        void* value = ::nfs::CodeAt<Loop4cfd10AttributeFn>(0x00454810u)(
            static_cast<char*>(object) + 0x200, 0x7e744600u, 0u);
        if (value == nullptr) {
            value = ::nfs::Named<Loop4cfd10DefaultFn>(&::nfs::attrib::DefaultValuePtr)(4u);
        }
        return At<unsigned>(value, 0x0u);
    }
    At<unsigned>(At<void*>(self, 0xcu), 0x18u) = 0;
    return 8;
}

}  // namespace nfs::audio

namespace nfs::audio {
using Boost4ecf40Fn = long double NFS_THISCALL(void* engine);
using Step4ecf40Fn = void NFS_THISCALL(void* self, unsigned step);
using Settled4ecf40Fn = unsigned char NFS_THISCALL(void* self);
using Blowoff4ecf40Fn = void NFS_THISCALL(void* self, unsigned a,
                                          unsigned b, unsigned c,
                                          unsigned d, unsigned level);

// 0x004ECF40, 247 bytes. Turbo update, active only with the byte +0x8. The
// boost of the engine +0x30 (slot +0x4C, answered wide) above the
// threshold 0x008EFA64 is kept scaled by 0.01 at +0xFC (one `fstp`), 0
// otherwise; the base update 0x004E66B0 and the spool 0x004DA510 run with
// the step. State +0xF8: 0 turns 1 once the boost is above the threshold;
// 1 turns 2 once it drops strictly below (`test ah,5` with `jp`), plays
// the blowoff with the car's +0xCC level (0x004DA2F0), clears +0x6C and
// spools again; 2 returns to 0 once 0x004DA470 says so. Thiscall,
// `ret 0x4`.

}  // namespace nfs::audio

namespace nfs::audio {
namespace {

}  // namespace



}  // namespace nfs::audio

NFS_BIND_CODE(0x004df110, nfs::audio::Switch_4df110);
NFS_DIAGNOSTIC_CODE(0x004df110, nfs::audio::Switch_4df110);
NFS_BIND_CODE(0x004e5540, nfs::sweep14::Construct_4e5540);
NFS_DIAGNOSTIC_CODE(0x004e5540, nfs::sweep14::Construct_4e5540);
NFS_BIND_CODE(0x004e8490, nfs::audio::Facing_4e8490);
NFS_DIAGNOSTIC_CODE(0x004e8490, nfs::audio::Facing_4e8490);
