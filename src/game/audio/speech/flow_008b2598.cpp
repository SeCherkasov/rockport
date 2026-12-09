#include "game/audio/legacy/class_008b2598.h"
#include "game/audio/speech/speech_speechflow.h"
#include "core/hook.h"

namespace nfs::audio {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}
} // namespace

__attribute__((naked, noipa)) unsigned char NFS_THISCALL CachedSpeechFlowDefaultSlot3(const Class_008B2598*) {
    asm volatile("movb $1, %%al\n\tret" ::: "eax");
}

// 7009B0: void thiscall0/RET0. The exact receiver is the existing 8B2598 owner.
// This remains its policy; no common-base inheritance/layout is inferred.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL Class_008B2598::Advance(void* self) {
    auto* const flow = static_cast<Speech_SpeechFlow*>(self);
    if (flow->currentState != 0u) {
        using ChangeStateFn = void NFS_THISCALL(void* self, int state);
        Slot<ChangeStateFn>(self, 0xc)(self, 0);
        return;
    }
    using ActionFn = void NFS_THISCALL(void* self);
    Slot<ActionFn>(self, 0x24)(self);
}
} // namespace nfs::audio

NFS_BIND_CODE(0x007009b0, nfs::audio::Class_008B2598::Advance);
NFS_DIAGNOSTIC_CODE(0x007009b0, nfs::audio::Class_008B2598::Advance);

NFS_BIND_CODE(0x007009d0, nfs::audio::CachedSpeechFlowDefaultSlot3);
NFS_DIAGNOSTIC_CODE(0x007009d0, nfs::audio::CachedSpeechFlowDefaultSlot3);
