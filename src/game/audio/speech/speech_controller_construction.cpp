#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/audio/speech/speech_reader_storage.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/audio/speech/speech_controller.h"

#include "core/hook.h"
#include "game/memory/pools/fast_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {

namespace {
using Word = unsigned __attribute__((may_alias));

// Only the constructor-observed words are described here. The reader's
// untouched first word, unknown gaps and the allocation's tail stay borrowed.
void Write(SpeechController* self, unsigned offset, unsigned value) {
    *reinterpret_cast<volatile Word*>(reinterpret_cast<unsigned>(self) + offset) = value;
}

unsigned BaseTable() { return NFS_AT(soundObjectBaseDispatch); }

struct ControllerConstruction {
    SpeechController* self;
    volatile int state = -1;
};

void UnwindConstruction(void* payload);

__attribute__((noipa, force_align_arg_pointer))
void ReleaseConstructedMember(void* payload) {
    auto& operation = *static_cast<ControllerConstruction*>(payload);
    auto& storage = *static_cast<volatile SpeechController*>(operation.self);
    const int active = operation.state;
    // FuncInfo 8E3D1C: each action enters its enclosing state before calling.
    operation.state = active - 1;
    if (active == 2) {
        // 880233 -> 70E640, vector subobject +74, without full-controller teardown.
        storage.vectorTable = BaseTable();
        void* const first = storage.vectorFirst;
        if (first != nullptr) {
            // Native SUB/SAR2/SHL2 clears the low two bits modulo 32 bits.
            const unsigned bytes = (reinterpret_cast<unsigned>(storage.vectorEnd) -
                                    reinterpret_cast<unsigned>(first)) & ~3u;
            memory::FastMem::Global().Free(first, bytes, nullptr);
        }
        storage.vectorFirst = nullptr;
        storage.vectorCurrent = nullptr;
        storage.vectorEnd = nullptr;
    } else if (active == 1) {
        // 880228 -> 70B230 is a tail relay to the reader release.
        reinterpret_cast<SpeechReaderStorage*>(operation.self->reader)->Release();
    } else if (active == 0) {
        // 880220 -> 6FF6D0 is exactly this base-vtable store.
        storage.table = BaseTable();
    }
}

__attribute__((noipa, force_align_arg_pointer))
void UnwindConstruction(void* payload) {
    auto& operation = *static_cast<ControllerConstruction*>(payload);
    while (operation.state >= 0) {
        // Keep the remaining actions protected if a cleanup itself unwinds.
        platform::RunWithRuntimeCleanup(ReleaseConstructedMember, UnwindConstruction, payload);
    }
}

__attribute__((noipa, force_align_arg_pointer))
void InitializeController(void* payload) {
    auto& operation = *static_cast<ControllerConstruction*>(payload);
    SpeechController* const self = operation.self;
    auto& storage = *static_cast<volatile SpeechController*>(self);
    storage.storage10 = nullptr;
    storage.storage20 = nullptr;
    storage.storage24 = nullptr;
    Write(self, 0x28, 0);
    storage.stream = nullptr;
    Write(self, 0x30, 0);
    Write(self, 0x34, 0);
    Write(self, 0x38, 0);
    Write(self, 0x3c, NFS_AT(sharedZeroSentinel));
    Write(self, 0x40, 0);
    storage.playback44 = 0;
    Write(self, 0x48, 0);
    Write(self, 0x4c, 0);
    storage.table = NFS_AT(rdata_008B24A8, 0x48);
    operation.state = 0;
    Write(self, 0x5c, 0);
    Write(self, 0x60, 0);
    Write(self, 0x64, 0);
    Write(self, 0x68, 0);
    // This is a DWORD at +70, unlike the byte in the NIS module constructor.
    Write(self, 0x70, 0);
    storage.vectorFirst = nullptr;
    storage.vectorCurrent = nullptr;
    storage.vectorEnd = nullptr;
    storage.vectorTable = NFS_AT(rdata_008B2628, 0x20);
    Write(self, 0x88, 0);
    Write(self, 0x8c, 0);
    *reinterpret_cast<volatile unsigned short*>(reinterpret_cast<unsigned>(self) + 0x94) = 0;
    storage.owned98 = nullptr;
    operation.state = 2;
    Write(self, 0xa0, 0x7fff);
    Write(self, 0xa4, 0x1000);
    Write(self, 0x9c, 0);
    Write(self, 0xa8, 0);
    Write(self, 0xac, 0);
    Write(self, 0xb0, 0);
    reinterpret_cast<SpeechReaderStorage*>(self->reader)->Release();
    // Re-read both homes after the callback, in native short-circuit order.
    if (storage.stream == nullptr &&
        *reinterpret_cast<const volatile Word*>(NFS_ADDR(::nfs::audio::AudioGates().speechEnabled)) != 0) {
        using Reserve = void NFS_THISCALL(void*, unsigned);
        CodeAt<Reserve>(0x00711d30u)(reinterpret_cast<unsigned char*>(self) + 0x78, 7);
    }
    Write(self, 0xa0, 0);
    Write(self, 0xa8, 0);
    Write(self, 0xa4, 0x1000);
    operation.state = -1;
}
}  // namespace

SpeechController* SpeechController::Construct(SpeechController* self) {
    ControllerConstruction operation{self};
    platform::RunWithRuntimeCleanup(InitializeController, UnwindConstruction, &operation);
    return self;
}

SpeechController* NFS_THISCALL SpeechController::ConstructEntry(SpeechController* self) {
    return Construct(self);
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x00716d20, nfs::audio::SpeechController::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x00716d20, nfs::audio::SpeechController::ConstructEntry);
