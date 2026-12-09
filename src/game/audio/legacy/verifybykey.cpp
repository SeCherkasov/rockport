#include "game/audio/registry/audio_group_registry.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {

int Verify_82cf50(const unsigned* bank, int index, const char* path);
}  // namespace nfs::audio



// VerifyByKey, EA library unit 22.

namespace nfs::audio {
// 0x0082D400, 85 bytes. The verify twin of 0x00830C90: under the
// registry (0x00829410/0x00829450) answers -18 when it is not taken, -43
// when the key is not active (0x0082E3E0) or has no command (0x0082CAA0),
// else 0x0082CF50's answer for (command, second, third). cdecl, `ret`.
using Verify82d400Fn = int(const unsigned* bank, int index,
                           const char* path);

int VerifyByKey_82d400(unsigned key, int index, const char* path) {
    if (::nfs::audio::AudioGroupRegistry::Acquire() == 0) {
        return -18;
    }
    int answer = -43;
    if (::nfs::audio::AudioGroupRegistry::SelectForRequest(key) != 0) {
        void* const command = ::nfs::audio::AudioGroupRegistry::FindCommand(key);
        if (command != nullptr) {
            answer = ::nfs::Named<Verify82d400Fn>(&::nfs::audio::Verify_82cf50)(
                static_cast<const unsigned*>(command), index, path);
        }
    }
    ::nfs::audio::AudioGroupRegistry::Release();
    return answer;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0082d400, nfs::audio::VerifyByKey_82d400);
NFS_DIAGNOSTIC_CODE(0x0082d400, nfs::audio::VerifyByKey_82d400);
