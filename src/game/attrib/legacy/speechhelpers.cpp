#include "game/audio/speech/scheduled_speech_event.h"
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
namespace nfs::audio {
void ReleaseFromGlobal_4b1ce0(void* block);
}  // namespace nfs::audio



// Bodies of zSpeech.obj that have no file of their own yet.

namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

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
// 0x007042D0, 192 bytes. cdecl, bare `ret`. The request's collection (its
// +0x08, no check for none) is asked for `interrupt` (0xAECBB4AD). When
// that is set and bit 1 of the request's byte +0x3E is clear, the request
// is torn down (0x004CCAB0, thiscall) and given back (0x004B1CE0, cdecl)
// before the handle is released, and the answer is true; otherwise false.
bool Interrupt_7042d0(void* request) {
    const unsigned key = SpeechHash(At<unsigned>(request, 0x8));
    return SpeechByte(key, 0xaecbb4adu, [request](unsigned char value) {
               if (value == 0 || (At<unsigned char>(request, 0x3e) & 2) != 0) {
                   return static_cast<unsigned char>(0);
               }

               using GiveBackFn = void(void* request);
               ::nfs::audio::ScheduledSpeechEvent::ReleaseAndUnregister(request);
               ::nfs::Named<GiveBackFn>(&::nfs::audio::ReleaseFromGlobal_4b1ce0)(request);
               return static_cast<unsigned char>(1);
           }) != 0;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x007042d0, nfs::attrib::Interrupt_7042d0);
NFS_DIAGNOSTIC_CODE(0x007042d0, nfs::attrib::Interrupt_7042d0);
