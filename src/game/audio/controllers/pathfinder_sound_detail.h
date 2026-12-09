#pragma once
#include "game/audio/device/registry_clock_device.h"
#include "game/audio/registry/audio_group_registry.h"
#include "game/audio/commands/sound_track_commands.h"
#include "game/audio/controllers/pathfinder_sound_controller.h"
#include "game/audio/controllers/pathfinder_voice_table.h"
#include "core/opaque.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
unsigned PATH_gettrackimp(unsigned);
void* PATH_createstreamimp(unsigned, int, int);
int Classify_829210(unsigned);
int Shutdown_82a020();
void Install_82bce0();

namespace pathfinderdetail {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
template<class T> volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    return Field<Fn*>(Field<void*>(object, 0), offset);
}
inline PathfinderVoice* volatile& VoiceSlot(unsigned index) {
    return pathfinder_voices::Slot(index);
}
inline PathfinderSoundController* Controller() {
    return Global<PathfinderSoundController* volatile>(NFS_AT(bss_00911EBC));
}
template<class T> void Hold(T& value) {
    asm volatile("" : "+r"(value) : : "memory");
}
void ClearEventsAfterActive(PathfinderVoice*);
void SendIncoming(volatile unsigned*);
int BuildTrack(unsigned index, char* name);
}  // namespace pathfinderdetail
}  // namespace nfs::audio
