#include "core/hook.h"
#include "game/attrib/legacy/speech_speechhashidmap.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void NFS_THISCALL HandleRelease(CollectionHandle* self);
void* DefaultValuePtr(unsigned);
}  // namespace nfs::attrib



// SpeechFlag, zSpeech.obj.

namespace nfs::attrib {
namespace {
using ::nfs::attrib::CollectionHandle;

// The speech collection key for `id` (the map at 0x009933F0,
// Speech::SpeechHashIDMap::GetHash, 0x004CB270, thiscall, `ret 0x4`).
unsigned SpeechHash(unsigned id) {
    return SpeechHashIDMap::Lookup(id);
}

// The byte `attribute` of the collection `key`: the handle is bound
// (0x004B8880), the value read (Attrib::Instance::GetAttributePointer,
// 0x00454810) or taken from the default area of size one (0x006269B0), and
// the handle released (0x0045A430). `then` runs before the release with the
// byte in hand, and its answer is the answer.
template <class Then>
unsigned char SpeechByte(unsigned key, unsigned attribute, Then then) {
    using DefaultFn = void*(unsigned size);
    using ReleaseFn = void NFS_THISCALL(CollectionHandle* self);
    CollectionHandle handle;
    CollectionHandle::BindSpeech(&handle, key);
    void* value = handle.ValuePointer(attribute, 0);
    if (value == nullptr) {
        value = ::nfs::Named<DefaultFn>(&::nfs::attrib::DefaultValuePtr)(1u);
    }
    const unsigned char answer = then(*static_cast<unsigned char*>(value));
    ::nfs::Named<ReleaseFn>(&::nfs::attrib::HandleRelease)(&handle);
    return answer;
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00704230, 150 bytes. cdecl, bare `ret`. The byte attribute 0xB6F42D73
// of the speech collection for `id`; an id with no collection answers 0.
unsigned char SpeechFlag_704230(unsigned id) {
    const unsigned key = SpeechHash(id);
    if (key == 0u) {
        return 0;
    }
    return SpeechByte(key, 0xb6f42d73u,
                      [](unsigned char value) { return value; });
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00704230, nfs::attrib::SpeechFlag_704230);
NFS_DIAGNOSTIC_CODE(0x00704230, nfs::attrib::SpeechFlag_704230);
