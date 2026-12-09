#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/speech/speech_flow_controller.h"
#include "game/audio/speech/speech_speechflow.h"

// ResetNodeFieldsAlt, zSpeech.obj.

namespace nfs::sweep03 {

namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) + offset);
}
}  // namespace

// 0x00700f00, vtable_008b1d98 slot 114
void NFS_THISCALL ResetNodeFieldsAlt(void* self) {
    auto* const flow = static_cast<::nfs::audio::Speech_SpeechFlow*>(self);
    auto* const object = static_cast<::nfs::audio::SpeechFlowController*>(self);
    object->field_18 = 0;
    At<unsigned>(self, 0x24) = 0;
    At<unsigned>(self, 0x28) = 0;
    At<unsigned>(self, 0x2C) = 0;
    At<unsigned>(self, 0x30) = 0;
    At<unsigned>(self, 0x34) = 0;
    At<unsigned>(self, 0x38) = 0;
    object->field_4c = 0;
    object->field_40 = 1;
    flow->currentState = static_cast<unsigned>(-1);
}

}  // namespace nfs::sweep03

NFS_BIND_CODE(0x00700f00, nfs::sweep03::ResetNodeFieldsAlt);
NFS_DIAGNOSTIC_CODE(0x00700f00, nfs::sweep03::ResetNodeFieldsAlt);
