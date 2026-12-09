#include "game/audio/effects/audio_system.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int Shutdown_81b93c();
}  // namespace nfs::audio



// Entry points that hand the sound objects over to their initialisation and
// shutdown code.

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

// 0x004B9020, 13 bytes. With a device at +0x7C shuts the library down
// (0x0081B93C, cdecl, answers 0); answers 0 either way (eax is the null
// word on the other path). Dead in the retail build. thiscall, no stack
// words, `ret`.
using Shutdown4b9020Fn = int();

int NFS_THISCALL Shutdown_4b9020(void* self) {
    if (At<void*>(self, 0x7c) == nullptr) {
        return 0;
    }
    return ::nfs::Named<Shutdown4b9020Fn>(&::nfs::audio::Shutdown_81b93c)();
}

// 0x004D1CC0, 11 bytes. InitializeSoundLoad: initialises the sound object
// held at 0x00911FA8 (0x004D1B30, thiscall, no stack words). Called by
// LoadGlobalChunks (0x00664780), which reads nothing back. cdecl, tail
// jump.

void InitializeSoundLoad_4d1cc0() {
    AudioSystem::Current()->InitializeResources();
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004b9020, nfs::audio::Shutdown_4b9020);
NFS_DIAGNOSTIC_CODE(0x004b9020, nfs::audio::Shutdown_4b9020);
NFS_BIND_CODE(0x004d1cc0, nfs::audio::InitializeSoundLoad_4d1cc0);
NFS_DIAGNOSTIC_CODE(0x004d1cc0, nfs::audio::InitializeSoundLoad_4d1cc0);
