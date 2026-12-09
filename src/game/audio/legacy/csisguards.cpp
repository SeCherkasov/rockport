#include "game/audio/banks/csis_instance_registry.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int ReleaseRegistryMutex();
int WaitRegistryMutex();
}  // namespace nfs::audio



// Registrar instance construction under its existing mutex.
// The adjacent native entries belong to separate operations.

namespace nfs::audio {
namespace {

using MutexFn = int();

}  // namespace

// 0x00831A8A. cdecl, three stack arguments, bare `ret`.
//
// The mutex pair at 0x00831029 / 0x0083103A is provided by the audio registrar. The
// result is held across the release, as in the original.
int Csis_Class_CreateInstance(unsigned first, unsigned second, void* out) {
    ::nfs::Named<MutexFn>(&::nfs::audio::WaitRegistryMutex)();
    const int result = csis_instances::CreateUnlocked(
        reinterpret_cast<void**>(first), reinterpret_cast<void*>(second),
        static_cast<void**>(out));
    ::nfs::Named<MutexFn>(&::nfs::audio::ReleaseRegistryMutex)();
    return result;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00831a8a, nfs::audio::Csis_Class_CreateInstance);
NFS_DIAGNOSTIC_CODE(0x00831a8a, nfs::audio::Csis_Class_CreateInstance);
