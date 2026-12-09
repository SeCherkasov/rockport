#include "game/audio/registry/audio_group_registry.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {

}  // namespace nfs::audio



// TakeField, EA library unit 22.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0082D270, 59 bytes. Takes the SND registry (0x00829410, cdecl) and
// answers its 0 when it will not come; otherwise looks the key up
// (0x0082CAA0, cdecl, one word), takes the word +0x12C of the record
// and clears it, drops the registry (0x00829450) and answers the taken
// word (0 without a record). cdecl, ret.

unsigned TakeField_82d270(unsigned key) {
    const int taken = ::nfs::audio::AudioGroupRegistry::Acquire();
    if (taken == 0) {
        return 0u;
    }
    void* const record = ::nfs::audio::AudioGroupRegistry::FindCommand(key);
    unsigned value = 0u;
    if (record != nullptr) {
        value = At<unsigned>(record, 0x12c);
        At<unsigned>(record, 0x12c) = 0u;
    }
    ::nfs::audio::AudioGroupRegistry::Release();
    return value;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0082d270, nfs::audio::TakeField_82d270);
NFS_DIAGNOSTIC_CODE(0x0082d270, nfs::audio::TakeField_82d270);
