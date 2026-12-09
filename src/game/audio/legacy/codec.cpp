#include "game/audio/registry/audio_group_registry.h"
#include "game/audio/formats/audio_parameter_record.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void* NFS_THISCALL Construct_82a280(void* self);
}  // namespace nfs::audio


// Declared here because the definitions live in a sibling file of the
// same wave, audio/devicetables.cpp, which replaces both addresses. The
// original calls these by address.
namespace nfs::audio {
}  // namespace nfs::audio

// Two shapes recur and are worth naming once. The lock is
// `mov al,ds:0x9C2974 / test al,al` followed by a wait on the semaphore whose
// handle lives at 0x009C29B0, and the answer is folded with `neg / sbb / inc`,
// which is `wait == 0`. The unlock always clears the pointer at 0x009C2964
// before releasing, and always releases exactly one.



namespace nfs::audio {
void* NFS_THISCALL Construct_834f6a(void* self, void* handle);
}  // namespace nfs::audio

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) +
                                       offset);
}

}  // namespace

// ---------------------------------------------------------------- registry

// 0x00829100. Replace the low fifteen bits of the word at +0x08 of the command
// the key names. The original writes it as three exclusive ors, which is the
// same masked insert.
int StoreLowBits_829100(unsigned key, unsigned value) {
    void* const command = nfs::audio::AudioGroupRegistry::FindCommand(key);
    if (command == nullptr) {
        return -8;
    }
    unsigned& word = At<unsigned>(command, 0x8);
    word = (word & ~0x7fffu) | (value & 0x7fffu);
    return 0;
}

// 0x008298D0. The word at +0x12C of the command the key names, or zero when
// there is no such command.
unsigned PATH_gettrackimp(unsigned key) {
    void* const command = nfs::audio::AudioGroupRegistry::FindCommand(key);
    if (command == nullptr) {
        return 0;
    }
    return At<unsigned>(command, 0x12c);
}

// ------------------------------------------------------------------ device

// 0x008293F0. The semaphore at this out of one handle, answering this.
void* NFS_THISCALL Construct_8293f0(void* self, void* handle) {
    nfs::audio::Construct_834f6a(self, handle);
    return self;
}

// 0x0082A260. A stdcall face on the cdecl reset at 0x0081D582.
int NFS_STDCALL Reset_82a260(void* record) {
    return nfs::audio::AudioParameterRecord::Reset(record);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00829100, nfs::audio::StoreLowBits_829100);
NFS_DIAGNOSTIC_CODE(0x00829100, nfs::audio::StoreLowBits_829100);
NFS_BIND_CODE(0x008293f0, nfs::audio::Construct_8293f0);
NFS_DIAGNOSTIC_CODE(0x008293f0, nfs::audio::Construct_8293f0);
NFS_BIND_CODE(0x008298d0, nfs::audio::PATH_gettrackimp);
NFS_DIAGNOSTIC_CODE(0x008298d0, nfs::audio::PATH_gettrackimp);
NFS_BIND_CODE(0x0082a260, nfs::audio::Reset_82a260);
NFS_DIAGNOSTIC_CODE(0x0082a260, nfs::audio::Reset_82a260);
