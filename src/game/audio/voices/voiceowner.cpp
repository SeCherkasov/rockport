#include "core/hook.h"
#include "core/original.h"

// A voice object's owner interface at +0x12C, which VoiceProperty
// (audio/voiceproperty.cpp) asks through its slots.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// Slot +0x18 of the owner: thiscall, one stack word -- the original's
// frame (`pop ebp; ret` right after the call) only holds if the callee
// removes the word itself.
using Describe829230Fn = int NFS_THISCALL(void* owner, void* frame);

// 0x00829230, 40 bytes. Without an owner the answer is -0x27; otherwise
// the owner (the original reads the pointer twice) is asked through slot
// +0x18 with the frame, and
// its answer is ours. Cdecl, bare `ret`.
int Describe_829230(void* object, void* frame) {
    if (At<void*>(object, 0x12c) == nullptr) {
        return -0x27;
    }
    void* const owner = At<void*>(object, 0x12c);
    return At<Describe829230Fn**>(owner, 0x0)[0x18 / 4](owner, frame);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00829230, nfs::audio::Describe_829230);
NFS_DIAGNOSTIC_CODE(0x00829230, nfs::audio::Describe_829230);
