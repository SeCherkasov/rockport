#if defined(__x86_64__)
#include "game/audio/vehicle/helicopter_effect_sound.h"
namespace nfs::audio { void HelicopterEffectSound::CreateVoice() { CreateHelicopterEffectVoice(*this); } }
#else
#include "game/audio/banks/message_bank_runtime.h"
#include "game/audio/vehicle/helicopter_effect_sound.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {

namespace {
template<class T> volatile T& Field(void* base, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
struct Creation {
    HelicopterEffectSound* sound;
    void* volatile raw = nullptr;
    volatile int stage = -1;
};
void ReleaseCreation(void* payload) {
    auto& context = *static_cast<Creation*>(payload);
    const int stage = context.stage;
    context.stage = -1;
    if (stage == 0) CodeAt<void(void*)>(0x004d7800u)(context.raw);
}
using ConstructVoice = void* NFS_THISCALL(
    void*, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned,
    unsigned, unsigned, unsigned, unsigned, unsigned, unsigned);
}

void HelicopterEffectSound::CreateVoice() {
    using RegisterName = void NFS_THISCALL(void*, void*);
    void* const world = *reinterpret_cast<void* volatile*>(NFS_AT(bss_00911FA8));
    CodeAt<RegisterName>(0x004b8db0u)(world, this);
    Creation context{this};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& context = *static_cast<Creation*>(payload);
        auto* const fields = static_cast<volatile HelicopterEffectSound*>(context.sound);
        void* const raw = ::nfs::audio::MessageBankRuntime::AllocateNodeLocked(0x34);
        context.raw = raw;
        context.stage = 0;  // Native arms the raw local even for null.
        void* built = nullptr;
        if (raw != nullptr) {
            // Native 4DFD1F..4DFD4E reads the twelve words backwards.
            const unsigned word11 = Field<unsigned>(context.sound, 0x54);
            const unsigned word10 = fields->unk_50;
            const unsigned word9 = fields->unk_4C;
            const unsigned word8 = fields->unk_48;
            const unsigned word7 = fields->unk_44;
            const unsigned word6 = Field<unsigned>(context.sound, 0x40);
            const unsigned word5 = Field<unsigned>(context.sound, 0x3c);
            const unsigned word4 = fields->unk_38;
            const unsigned word3 = fields->unk_34;
            const unsigned word2 = fields->unk_30;
            const unsigned word1 = fields->unk_2C;
            const unsigned word0 = fields->unk_28;
            built = CodeAt<ConstructVoice>(0x004d7810u)(raw,
                word0, word1, word2, word3, word4, word5,
                word6, word7, word8, word9, word10, word11);
        }
        fields->voice = built;
        void* const levels = fields->levels;
        if (levels != nullptr) Field<unsigned>(levels, 0x3c) = 1;
        context.stage = -1;
    }, ReleaseCreation, &context);
}
}  // namespace nfs::audio

#endif
