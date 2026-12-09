#include "game/audio/registry/audio_group_registry.h"
#include "game/audio/commands/sound_track_commands.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// StopPath, zEAXSound2.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x004DF2D0, 64 bytes. Stops the current path: +0x150 becomes -1,
// PATH_clearallevents (0x0082C730, cdecl) gets 0x0F000000, PATH_stop
// (0x00829310, cdecl) gets the handle at +0x4C of the current 0x74-byte
// slot (index at +0x13C), and that slot's +0x34 is cleared (the index
// read again). Thiscall, bare `ret` (vtable 0x00899B80 slot 13).

void NFS_THISCALL StopPath_4df2d0(void* self) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    At<int>(at, 0x150) = -1;
    SoundTrackCommands::ClearEvents(0x0f000000u);
    AudioGroupRegistry::StopTracks(
        At<unsigned>(at + At<int>(at, 0x13c) * 0x74, 0x4c));
    At<int>(at + At<int>(at, 0x13c) * 0x74, 0x34) = 0;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004df2d0, nfs::audio::StopPath_4df2d0);
NFS_DIAGNOSTIC_CODE(0x004df2d0, nfs::audio::StopPath_4df2d0);
