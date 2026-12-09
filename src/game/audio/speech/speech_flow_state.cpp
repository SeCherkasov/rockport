#include "core/original_data/shared/text_tokens.h"
#include "game/message/names/shared_message_keys.h"
#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/speech/speech_flow_controller.h"
#include "game/audio/state/audio_resource_names.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs { unsigned HashString(const char* text); }
namespace nfs::frontend { void NFS_THISCALL Hermes_Message_Deliver(void* self); }

namespace nfs::audio {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
using HashFn = unsigned(const char* text);
using PostFn = unsigned(void*, unsigned, unsigned, unsigned);

unsigned Register(void* self, unsigned name, unsigned handler) {
    const unsigned target =
        ::nfs::Named<HashFn>(&::nfs::HashString)(reinterpret_cast<const char*>(name));
    return ::nfs::CodeAt<PostFn>(0x007064e0u)(self, handler, target, 0u);
}
} // namespace

// 70D880: native4 thiscall0/RET0, full self reply. No new cleanup-on-throw.
__attribute__((force_align_arg_pointer))
SpeechFlowController* NFS_THISCALL SpeechFlowController::Construct(SpeechFlowController* object) {
    object->InitializeFlowFields();
    object->RegisterFlowEvents();
    object->field_c = 0u;
    object->field_4 = 0xffffffffu;
    return object;
}

void SpeechFlowController::InitializeFlowFields() {
    void* const self = this;
    auto* const obj = this;
    obj->field_4 = 0u;
    obj->field_8 = 0xffffffffu;
    obj->field_c = 0u;
    obj->field_0 = NFS_AT(rdata_008B1D98, 0x1b4);
    obj->field_10 = 0u;
    obj->field_14 = 0u;
    obj->field_18 = 0u;
    obj->field_1c = 0u;
    obj->field_20 = 0u;
    obj->field_24 = 0u;
    obj->field_28 = 0u;
    obj->field_2c = 0u;
    obj->field_30 = 0u;
    obj->field_34 = 0u;
    obj->field_38 = 0u;
    At<unsigned>(self, 0x3cu) = 0xffffffffu;
    obj->field_40 = 1u;
    obj->field_44 = 0u;
    obj->field_4d = 0u;
}

// Each receipt is stored before registering the next handler. Initial fields
// precede callbacks; the final canonical stores follow the fifth receipt.
void SpeechFlowController::RegisterFlowEvents() {
    void* const self = this;
    auto* const obj = this;
    obj->field_50 = Register(self, reinterpret_cast<unsigned>(::nfs::audio::resource_names::PartUpdate()),
                                         reinterpret_cast<unsigned>(&SpeechFlowController::ApplyMode));
    obj->field_54 = Register(self, reinterpret_cast<unsigned>(::nfs::audio::resource_names::Initialize()),
                                         CodeAddress(0x0070aca0u));
    obj->field_58 = Register(self, NFS_AT(terminateEventToken),
                                         CodeAddress(0x00700d70u));
    obj->field_5c = Register(self, NFS_AT(rdata_00896E84),
                                         CodeAddress(0x00700d80u));
    obj->field_60 = Register(self, NFS_AT(rdata_008B2498),
                                         CodeAddress(0x00700d90u));
}

// 704C00: native4 void thiscall1(next DWORD)/RET4.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL SpeechFlowController::EnterState(SpeechFlowController* object, int next) {
    void* pursuit;
    if (!object->BeginTransition(next, pursuit)) {
        return;
    }
    unsigned kind;
    if (object->SelectTransitionKind(next, pursuit, kind)) {
        object->PublishTransition(kind);
    }
}

bool SpeechFlowController::BeginTransition(int next, void*& pursuit) {
    const int current = __builtin_bit_cast(int, field_4);
    if (next == current) {
        return false;
    }
    pursuit = *reinterpret_cast<void* const*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (current != 0x14d) {
        field_8 = static_cast<unsigned>(current);
    }
    field_4 = 0x14d;
    field_18 = *reinterpret_cast<const unsigned*>(NFS_AT(publishedWorldClockTicks));
    field_c = 1u;
    return true;
}

bool SpeechFlowController::SelectTransitionKind(int next, void* pursuit, unsigned& kind) {
    void* const self = this;
    auto* const object = this;
    const int mode = object->field_3c;
    switch (next) {
    case 0:
        if (mode == 4) {
            return false;
        }
        kind = 0xa;
        break;
    case 1:
        if (mode == 1) {
            return false;
        }
        kind = 0xb;
        break;
    case 2:
        if (mode == 3) {
            return false;
        }
        kind = 0xc;
        break;
    case 3:
        At<unsigned>(self, 0x34) = 0u;
        if (mode == 2) {
            return false;
        }
        kind = 0xd;
        break;
    case 999: {
        if (mode == 5 || mode == 6 || mode == 7) {
            return false;
        }
        const int state = At<int>(pursuit, 0x138);
        if (state == 999 || state == -1) {
            return false;
        }
        kind = 0xe;
        break;
    }
    default:
        return false;
    }
    return true;
}

void SpeechFlowController::PublishTransition(unsigned kind) {
    const unsigned text = NFS_AT(eventMessageKey);
    using HashFn = unsigned(const char* text);
    using BuildFn = void* NFS_THISCALL(void* self, unsigned, unsigned,
                                       unsigned, unsigned);
    using DeliverFn = void NFS_THISCALL(void* self);
    const unsigned key =
        ::nfs::Named<HashFn>(&::nfs::HashString)(reinterpret_cast<const char*>(text));
    unsigned char storage[0x20];
    void* const message =
        ::nfs::CodeAt<BuildFn>(0x00405da0u)(storage, 0u, kind, 0u, 0u);
    At<unsigned>(message, 0x4) = key;
    ::nfs::Named<DeliverFn>(&::nfs::frontend::Hermes_Message_Deliver)(message);
}
} // namespace nfs::audio

NFS_BIND_CODE(0x0070d880, nfs::audio::SpeechFlowController::Construct);
NFS_DIAGNOSTIC_CODE(0x0070d880, nfs::audio::SpeechFlowController::Construct);
NFS_BIND_CODE(0x00704c00, nfs::audio::SpeechFlowController::EnterState);
NFS_DIAGNOSTIC_CODE(0x00704c00, nfs::audio::SpeechFlowController::EnterState);
