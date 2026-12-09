#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void* GetSlot_4b3210(void* handle, unsigned key);
}  // namespace nfs::audio



// One more relay of the sound library's table at the end of the image
// (unassigned_28.obj), next to audio/streamrelays.cpp and
// audio/streamrelays2.cpp: the second hop 0x00862BD1 reaches.

namespace nfs::audio {

// 0x004B3210, GetSlot_4b3210 (audio/momentleaves.cpp): cdecl, two words,
// answers the record's second word or null.
using Slot862d15Fn = void*(void* handle, unsigned key);

// 0x00862D15, 9 bytes. `push ebp; mov ebp,esp; pop ebp; jmp 0x004B3210`:
// both words go through untouched and the answer is the target's.
// Reached from the relay at 0x00862BD1 (audio/streamrelays2.cpp). Cdecl,
// tail `jmp`.
void* Relay_862d15(void* handle, unsigned key) {
    return ::nfs::Named<Slot862d15Fn>(&::nfs::audio::GetSlot_4b3210)(handle, key);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00862d15, nfs::audio::Relay_862d15);
NFS_DIAGNOSTIC_CODE(0x00862d15, nfs::audio::Relay_862d15);
