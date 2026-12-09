#pragma once

#include <cstddef>

namespace nfs::audio {

struct MixMapCallbacks {
    using FindBlock = unsigned(unsigned key);
    using PublishBlock = void*(unsigned key, unsigned* block);
    // The stdcall adapter forwards the full EAX; master channel construction
    // checks AL. Keep the physical return width at the shared callback slot.
    using EmitInput = unsigned(unsigned key, void* area);
    using FindVoiceReference = void*(unsigned index);
    using CompleteMixMap = void();

    FindBlock* findBlock;
    PublishBlock* publishBlock;
    EmitInput* emitInput;
    FindVoiceReference* findVoiceReference;
    CompleteMixMap* completeMixMap;

    static MixMapCallbacks& Slots() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return slots_;
#else
        return *reinterpret_cast<MixMapCallbacks*>(0x00914400u);
#endif
    }

    static void InstallRaw(unsigned first, unsigned second, unsigned third,
                           unsigned fourth, unsigned fifth) {
        auto& slots = Slots();
        slots.findBlock = reinterpret_cast<FindBlock*>(first);
        slots.publishBlock = reinterpret_cast<PublishBlock*>(second);
        slots.emitInput = reinterpret_cast<EmitInput*>(third);
        slots.findVoiceReference = reinterpret_cast<FindVoiceReference*>(fourth);
        slots.completeMixMap = reinterpret_cast<CompleteMixMap*>(fifth);
    }

private:
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static MixMapCallbacks slots_;
#endif
};

static_assert(sizeof(MixMapCallbacks) == 0x14);
static_assert(offsetof(MixMapCallbacks, findBlock) == 0x00);
static_assert(offsetof(MixMapCallbacks, publishBlock) == 0x04);
static_assert(offsetof(MixMapCallbacks, emitInput) == 0x08);
static_assert(offsetof(MixMapCallbacks, findVoiceReference) == 0x0c);
static_assert(offsetof(MixMapCallbacks, completeMixMap) == 0x10);

}  // namespace nfs::audio
