#include "game/memory/release_transport.h"
#include "game/memory/scalar_deleting_entry.h"
#include "core/original_data/shared/objects.h"
#include "game/audio/speech/speech_speechflow.h"
#include "core/hook.h"

// Speech::SpeechFlow, zSpeech.obj.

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
using ChangeStateFn = void NFS_THISCALL(void* self, int state);
}  // namespace


// Retail defaults in native interface tables. Keep their exact stack return.
__attribute__((naked, noipa)) void NFS_THISCALL Speech_SpeechFlow::OnCopRemoved(Speech_SpeechFlow*, unsigned) {
    asm volatile("ret $4");
}
__attribute__((naked, noipa)) void NFS_THISCALL Speech_SpeechFlow::OnCopAdded(Speech_SpeechFlow*, unsigned) {
    asm volatile("ret $4");
}

// 0x00700680, 20 bytes, five vtable slots. Stores the new state at +0x04
// and, when it differs, the previous one at +0x08. Thiscall, one stack
// word, `ret 0x4`.
void NFS_THISCALL Speech_SpeechFlow::ChangeStateTo(void* self, int state) {
    auto& flow = *static_cast<Speech_SpeechFlow*>(self);
    const int previous = flow.currentState;
    flow.currentState = state;
    if (state != previous) {
        flow.previousState = previous;
    }
}

// 0x006FE610, 19 bytes, slot 69 of 0x008B1D98. Changes state to minus
// one (slot +0x0C, one word) and clears the word at +0x0C. Thiscall,
// `ret`.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL Speech_SpeechFlow::Stop(void* self) {
    auto* const flow = static_cast<::nfs::audio::Speech_SpeechFlow*>(self);
    Slot<ChangeStateFn>(self, 0xcu)(self, -1);
    flow->field_c = 0u;
}


__attribute__((naked, noipa))
void NFS_THISCALL Speech_SpeechFlow::RestoreBaseTable(Speech_SpeechFlow*) {
    asm volatile("movl $%c[table],(%%ecx)\n\tret"
                 : : [table] "i"(NFS_AT(rdata_008B1D98, 0x100)) : "memory");
}

__attribute__((naked, noipa))
Speech_SpeechFlow* NFS_THISCALL Speech_SpeechFlow::DeleteBase(Speech_SpeechFlow*, unsigned) {
    NFS_DELETE_AFTER_BASE_DISPATCH(NFS_AT(rdata_008B1D98, 0x100), &memory::runtime::ReleaseUnspecified);
}


int NFS_THISCALL SpeechFlowCurrentStateEntry(const Speech_SpeechFlow* flow) {
    return flow->currentState;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00700680, nfs::audio::Speech_SpeechFlow::ChangeStateTo);
NFS_DIAGNOSTIC_CODE(0x00700680, nfs::audio::Speech_SpeechFlow::ChangeStateTo);
NFS_BIND_CODE(0x006fe610, nfs::audio::Speech_SpeechFlow::Stop);
NFS_DIAGNOSTIC_CODE(0x006fe610, nfs::audio::Speech_SpeechFlow::Stop);

NFS_BIND_CODE(0x007006a0, nfs::audio::Speech_SpeechFlow::RestoreBaseTable);
NFS_DIAGNOSTIC_CODE(0x007006a0, nfs::audio::Speech_SpeechFlow::RestoreBaseTable);
NFS_BIND_CODE(0x007046b0, nfs::audio::Speech_SpeechFlow::DeleteBase);
NFS_DIAGNOSTIC_CODE(0x007046b0, nfs::audio::Speech_SpeechFlow::DeleteBase);

NFS_BIND_CODE(0x00700660, nfs::audio::SpeechFlowCurrentStateEntry);
NFS_DIAGNOSTIC_CODE(0x00700660, nfs::audio::SpeechFlowCurrentStateEntry);

NFS_BIND_CODE(0x007006b0, nfs::audio::Speech_SpeechFlow::OnCopRemoved);
NFS_DIAGNOSTIC_CODE(0x007006b0, nfs::audio::Speech_SpeechFlow::OnCopRemoved);
NFS_BIND_CODE(0x007006c0, nfs::audio::Speech_SpeechFlow::OnCopAdded);
NFS_DIAGNOSTIC_CODE(0x007006c0, nfs::audio::Speech_SpeechFlow::OnCopAdded);
