#include "game/sim/tasks/task_queue.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// SetDefaults, zSpeech.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x006FEA90, 35 bytes. Store 0.1f under the key at +0x4C and 0.25f under
// the key at +0x50; the answer of the
// second is left in eax. thiscall, bare `ret`.
void* NFS_THISCALL SetDefaults_6fea90(void* self) {
    ::nfs::sim::TaskQueue::SetPeriodEncoded(At<unsigned>(self, 0x4c),
                                        0x3dcccccdu);
    return ::nfs::sim::TaskQueue::SetPeriodEncoded(At<unsigned>(self, 0x50), 0x3e800000u);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x006fea90, nfs::audio::SetDefaults_6fea90);
NFS_DIAGNOSTIC_CODE(0x006fea90, nfs::audio::SetDefaults_6fea90);
