#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/audio/speech/speech_reader_storage.h"
#include "game/audio/speech/speech_controller.h"

#include "core/hook.h"
#include "game/audio/banks/message_bank_record_binding.h"
#include "game/audio/legacy/audiomem.h"
#include "game/audio/streams/sound_stream_channel.h"
#include "game/memory/pools/fast_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
void NFS_THISCALL TearDown_70e6b0(void* self);
}

namespace nfs::audio {
namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
unsigned BaseTable() { return NFS_AT(soundObjectBaseDispatch); }

struct ControllerLifetime {
    SpeechController* self;
    volatile int stage = -1;
};

void ReleaseVector(SpeechController& self, void* first) {
    auto& storage = static_cast<volatile SpeechController&>(self);
    if (first != nullptr) {
        // Native SUB/SAR2/SHL2 preserves unsigned wrap, clearing the low bits.
        const unsigned bytes = (reinterpret_cast<unsigned>(storage.vectorEnd) -
                                reinterpret_cast<unsigned>(first)) & ~3u;
        memory::FastMem::Global().Free(first, bytes, nullptr);
    }
    storage.vectorFirst = nullptr;
    storage.vectorCurrent = nullptr;
    storage.vectorEnd = nullptr;
}

void UnwindController(void* payload);

void ReleaseNextMember(void* payload) {
    auto& lifetime = *static_cast<ControllerLifetime*>(payload);
    auto& storage = *static_cast<volatile SpeechController*>(lifetime.self);
    const int stage = lifetime.stage;
    // Each unwind action advances to its enclosing state before the call.
    lifetime.stage = stage - 1;
    if (stage == 2) {
        // 87FD23 -> 70E640: only the vector subobject at self+74.
        storage.vectorTable = BaseTable();
        ReleaseVector(*lifetime.self, storage.vectorFirst);
    } else if (stage == 1) {
        // 87FD18 -> 70B230 is a tail relay to the accepted reader release.
        reinterpret_cast<SpeechReaderStorage*>(lifetime.self->reader)->Release();
    } else if (stage == 0) {
        // 87FD10 -> 6FF6D0 is exactly this base vtable store.
        storage.table = BaseTable();
    }
}

void UnwindController(void* payload) {
    auto& lifetime = *static_cast<ControllerLifetime*>(payload);
    while (lifetime.stage >= 0) {
        platform::RunWithRuntimeCleanup(ReleaseNextMember, UnwindController, payload);
    }
}

void DestroyController(void* payload) {
    auto& lifetime = *static_cast<ControllerLifetime*>(payload);
    SpeechController& self = *lifetime.self;
    auto& storage = static_cast<volatile SpeechController&>(self);
    storage.table = NFS_AT(rdata_008B24A8, 0x48);
    lifetime.stage = 2;
    TearDown_70e6b0(&self);

    SoundStreamChannel* const stream = storage.stream;
    if (stream != nullptr) {
        reinterpret_cast<SoundStreamBuffer*>(reinterpret_cast<unsigned>(stream) + 4u)->Stop();
    }
    void* const storage20 = storage.storage20;
    if (storage20 != nullptr) {
        AudioFree(kPool, storage20);
        storage.storage20 = nullptr;
    }
    void* const globalStorage = Global<void*>(NFS_AT(bss_0099227C));
    if (globalStorage != nullptr) {
        AudioFree(kPool, globalStorage);
        Global<void*>(NFS_AT(bss_0099227C)) = nullptr;
    }
    void* const storage10 = storage.storage10;
    if (storage10 != nullptr) {
        AudioFree(kPool, storage10);
        storage.storage10 = nullptr;
        storage.storage24 = nullptr;
    }
    void* const binding = Global<void*>(NFS_AT(bss_00992274));
    if (binding != nullptr) {
        MessageBankRecordBinding::Detach(binding);
        AudioFree(kPool, Global<void*>(NFS_AT(bss_00992274)));
        Global<void*>(NFS_AT(bss_00992274)) = nullptr;
    }
    reinterpret_cast<SpeechReaderStorage*>(self.reader)->Release();
    if (storage.stream != nullptr) {
        (void)Global<void*>(NFS_AT(bss_009120E4));
        storage.stream = nullptr;
    }
    ReleaseVector(self, storage.vectorFirst);
    void* const owned = storage.owned98;
    storage.playback44 = 0;
    if (owned != nullptr) {
        using Dispose = void NFS_THISCALL(void*, unsigned);
        void* const table = *reinterpret_cast<void* const volatile*>(owned);
        auto* const dispose = *reinterpret_cast<Dispose* const volatile*>(table);
        dispose(owned, 1);
    }
    storage.owned98 = nullptr;
    storage.vectorTable = BaseTable();
    // 70F455 reads this pending cell before changing EH state at 70F45A.
    void* const baseVector = storage.vectorFirst;
    lifetime.stage = 1;
    ReleaseVector(self, baseVector);
    lifetime.stage = 0;
    reinterpret_cast<SpeechReaderStorage*>(self.reader)->Release();
    storage.table = BaseTable();
    lifetime.stage = -1;
}
}  // namespace

void SpeechController::Destroy() {
    ControllerLifetime lifetime{this};
    platform::RunWithRuntimeCleanup(DestroyController, UnwindController, &lifetime);
}

SpeechController* SpeechController::Delete(unsigned flags) {
    return DeleteIncoming(this, &flags);
}

SpeechController* SpeechController::DeleteIncoming(
    SpeechController* self, const volatile unsigned* flags) {
    self->Destroy();
    // 70FF88 reads the actual caller's low flag byte only after destruction.
    if ((*reinterpret_cast<const volatile unsigned char*>(flags) & 1u) != 0) {
        AudioFree(kPool, self);
    }
    return self;
}

void NFS_THISCALL SpeechController::DestroyEntry(SpeechController* self) {
    self->Destroy();
}

SpeechController* NFS_THISCALL SpeechController::DeleteEntry(SpeechController*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 8\n\tcall %c[body]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&SpeechController::DeleteIncoming) : "memory");
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x0070f330, nfs::audio::SpeechController::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x0070f330, nfs::audio::SpeechController::DestroyEntry);
NFS_BIND_CODE(0x0070ff80, nfs::audio::SpeechController::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x0070ff80, nfs::audio::SpeechController::DeleteEntry);
