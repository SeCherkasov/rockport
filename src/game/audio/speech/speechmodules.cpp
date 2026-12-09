#include "game/audio/speech/speech_eventhistory.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/audio/speech/speech_module_slots.h"

// Two bodies the database kept as one record at 0x006FED90: the speech
// module's slot 0x38 by index, and the address of the object at
// 0x00992718. Neither has a reference left in the image. Next to
// audio/isplaying.cpp, which reads the same module table 0x0099222C.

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

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x006FED90, 13 bytes (ends at the tail jump 0x006FED9D). The module of
// the index in the table 0x0099222C answers its slot 0x38: in both module
// tables (0x008B2228, 0x008B24F0) a thiscall of no words that reads one
// global (0x0070CFA0, 0x0070F4D0). No null guard, as in the original.
// cdecl, one word, the answer handed on by the tail jump.
using Slot6fed90Fn = int NFS_THISCALL(void* self);

int ModuleSlot38_6fed90(int index) {
    void* const module = ReadSpeechModuleSlot(index);
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    if (static_cast<unsigned>(index) >= 2u) return 0;
#endif
    return Slot<Slot6fed90Fn>(module, 0x38)(module);
}

// 0x006FEDA0, 6 bytes. Answers the address 0x00992718 (the object that
// audio/enginetablesteardown.cpp releases through its vtable). cdecl,
// bare `ret`.
void* Object_6feda0() {
    return reinterpret_cast<unsigned char*>(&::nfs::audio::SharedSpeechHistory());
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x006fed90, nfs::audio::ModuleSlot38_6fed90);
NFS_DIAGNOSTIC_CODE(0x006fed90, nfs::audio::ModuleSlot38_6fed90);
NFS_BIND_CODE(0x006feda0, nfs::audio::Object_6feda0);
NFS_DIAGNOSTIC_CODE(0x006feda0, nfs::audio::Object_6feda0);
