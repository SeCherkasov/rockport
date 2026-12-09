#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/audio/speech/speech_event_ring.h"
#include "game/audio/speech/speech_reader_storage.h"
#include "game/audio/speech/speech_module.h"

#include "core/hook.h"
#include "game/audio/banks/message_bank_record_binding.h"
#include "game/audio/legacy/audiomem.h"
#include "game/audio/streams/sfxobj_nisstream.h"
#include "game/audio/streams/sound_stream_buffer.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
using Word = unsigned __attribute__((may_alias));
unsigned Address(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
unsigned Read(unsigned address) { return *reinterpret_cast<const volatile Word*>(address); }
void Write(unsigned address, unsigned word) { *reinterpret_cast<volatile Word*>(address) = word; }
void ClearByte(unsigned address) { *reinterpret_cast<volatile unsigned char*>(address) = 0; }
unsigned At(SpeechModule* self, unsigned offset) { return Address(self) + offset; }
void* Pointer(unsigned address) { return reinterpret_cast<void*>(Read(address)); }
SpeechReaderStorage* ListMember(SpeechModule* self) {
    return reinterpret_cast<SpeechReaderStorage*>(reinterpret_cast<unsigned char*>(self) + 0x58);
}

// The complete native base cleanup is this single vtable store (6FF6D0).
__attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL ResetBase(SpeechModule* self) {
    Write(At(self, 0), NFS_AT(soundObjectBaseDispatch));
}

// Native member +7C only clears the borrowed record's byte; it does not free it.
__attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL ClearPendingReference(SpeechModule* self) {
    void* const pending = Pointer(At(self, 0x7c));
    if (pending != nullptr) ClearByte(Address(pending) + 0x18);
}

struct LifetimeOperation {
    SpeechModule* self;
    volatile int state;
    unsigned reply;
};

// Both native FuncInfo maps have states 2 -> 1 -> 0 -> -1. Disarm the
// current action before calling it, leaving the remaining actions protected.
__attribute__((noipa, force_align_arg_pointer))
void ReleaseNextLifetime(void* payload) {
    auto& operation = *static_cast<LifetimeOperation*>(payload);
    const int active = operation.state;
    operation.state = active - 1;
    switch (active) {
    case 2: ClearPendingReference(operation.self); break;
    case 1: ListMember(operation.self)->Release(); break;
    case 0: ResetBase(operation.self); break;
    }
}

__attribute__((noipa, force_align_arg_pointer))
void UnwindLifetime(void* payload) {
    auto& operation = *static_cast<LifetimeOperation*>(payload);
    while (operation.state >= 0) {
        // The outer cleanup scope has already been disarmed. A fresh scope
        // must own the next state if this action itself unwinds.
        platform::RunWithRuntimeCleanup(ReleaseNextLifetime, UnwindLifetime, payload);
    }
}

__attribute__((noipa, force_align_arg_pointer))
void ConstructModule(void* payload) {
    auto& operation = *static_cast<LifetimeOperation*>(payload);
    SpeechModule* const self = operation.self;
    Write(At(self, 0x10), 0);
    Write(At(self, 0x20), 0);
    Write(At(self, 0x24), 0);
    Write(At(self, 0x28), 0);
    Write(At(self, 0x2c), 0);
    Write(At(self, 0x30), 0);
    Write(At(self, 0x34), 0);
    Write(At(self, 0x38), 0);
    Write(At(self, 0x3c), NFS_AT(sharedZeroSentinel));
    Write(At(self, 0x40), 0);
    Write(At(self, 0x44), 0);
    Write(At(self, 0x48), 0);
    Write(At(self, 0x4c), 0);
    Write(At(self, 0), NFS_AT(rdata_008B21EC, 0x3c));
    operation.state = 0;
    Write(At(self, 0x5c), 0);
    Write(At(self, 0x60), 0);
    Write(At(self, 0x64), 0);
    Write(At(self, 0x68), 0);
    ClearByte(At(self, 0x70));
    Write(At(self, 0x74), 0);
    ClearByte(At(self, 0x78));
    Write(At(self, 0x80), 0);
    Write(At(self, 0x7c), 0);
    Write(At(self, 0x84), 0xffffffffu);
    Write(At(self, 0x88), 0xffffffffu);
    *reinterpret_cast<volatile unsigned short*>(At(self, 0x8c)) = 0;
    operation.state = 2;
    ListMember(self)->Release();
    auto* const source = static_cast<SFXObj_NISStream*>(Pointer(At(self, 0x4c)));
    if (source != nullptr) SFXObj_NISStream::FinishRequest(source);
    Write(At(self, 0x2c), 0);
    operation.state = -1;
}

void FreeAndClear(unsigned field) {
    void* const block = Pointer(field);
    if (block != nullptr) {
        AudioFree(kPool, block);
        Write(field, 0);
    }
}

__attribute__((noipa, force_align_arg_pointer))
void DestroyModule(void* payload) {
    auto& operation = *static_cast<LifetimeOperation*>(payload);
    SpeechModule* const self = operation.self;
    Write(At(self, 0), NFS_AT(rdata_008B21EC, 0x3c));
    void* const stream = Pointer(At(self, 0x2c));
    operation.state = 2;
    if (stream != nullptr) {
        reinterpret_cast<SoundStreamBuffer*>(Address(stream) + 4)->Stop();
    }
    FreeAndClear(At(self, 0x20));
    FreeAndClear(NFS_AT(bss_00992290));
    void* const owned = Pointer(At(self, 0x10));
    if (owned != nullptr) {
        AudioFree(kPool, owned);
        Write(At(self, 0x10), 0);
        Write(At(self, 0x24), 0);
    }
    void* const binding = Pointer(NFS_AT(bss_00992288));
    if (binding != nullptr) {
        MessageBankRecordBinding::Detach(binding);
        AudioFree(kPool, Pointer(NFS_AT(bss_00992288)));
        Write(NFS_AT(bss_00992288), 0);
    }
    SpeechEventRing::BankPublicationFlag() = 0u;
    FreeAndClear(At(self, 0x7c));
    ListMember(self)->Release();
    if (Read(At(self, 0x2c)) != 0) {
        (void)Read(NFS_AT(bss_009120E4));
        Write(At(self, 0x2c), 0);
    }
    ClearPendingReference(self);
    // The pending reference and list are no longer armed when the explicit
    // member destructor runs. An exception there cleans only the base.
    operation.state = 0;
    operation.reply = ListMember(self)->Release();
    Write(At(self, 0), NFS_AT(soundObjectBaseDispatch));
    operation.state = -1;
}

__attribute__((noipa, force_align_arg_pointer))
SpeechModule* DeleteIncoming(SpeechModule* self, volatile unsigned char* actual) {
    SpeechModule::Destroy(self);
    if ((actual[0] & 1u) != 0) AudioFree(kPool, self);
    return self;
}
}  // namespace

SpeechModule* NFS_THISCALL SpeechModule::Construct(SpeechModule* self) {
    LifetimeOperation operation{self, -1, 0};
    platform::RunWithRuntimeCleanup(ConstructModule, UnwindLifetime, &operation);
    return self;
}

unsigned NFS_THISCALL SpeechModule::Destroy(SpeechModule* self) {
    LifetimeOperation operation{self, -1, 0};
    platform::RunWithRuntimeCleanup(DestroyModule, UnwindLifetime, &operation);
    return operation.reply;
}

SpeechModule* NFS_THISCALL SpeechModule::DeleteEntry(SpeechModule*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 8\n\tcall %c[body]\n\t"
                 "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&DeleteIncoming) : "memory");
}

// These three tiny adapters retain the inherited-EBP ABI of the borrowed
// constructor FuncInfo. The new lifecycle uses UnwindLifetime instead.
void SpeechModule::UnwindBaseEntry() {
    asm volatile("mov -16(%%ebp),%%ecx\n\tjmp %c[target]"
        : : [target] "i"(&ResetBase) : "memory");
}
void SpeechModule::UnwindListEntry() {
    asm volatile("mov -16(%%ebp),%%ecx\n\tadd $88,%%ecx\n\tjmp %c[target]"
        : : [target] "i"(&SpeechReaderStorage::ReleaseEntry) : "memory");
}
void SpeechModule::UnwindPendingEntry() {
    asm volatile("mov -16(%%ebp),%%ecx\n\tjmp %c[target]"
        : : [target] "i"(&ClearPendingReference) : "memory");
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x0070ced0, nfs::audio::SpeechModule::Construct);
NFS_DIAGNOSTIC_CODE(0x0070ced0, nfs::audio::SpeechModule::Construct);
NFS_BIND_CODE(0x0070cfd0, nfs::audio::SpeechModule::Destroy);
NFS_DIAGNOSTIC_CODE(0x0070cfd0, nfs::audio::SpeechModule::Destroy);
NFS_BIND_CODE(0x0070e810, nfs::audio::SpeechModule::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x0070e810, nfs::audio::SpeechModule::DeleteEntry);
NFS_BIND_CODE(0x0087fb70, nfs::audio::SpeechModule::UnwindBaseEntry);
NFS_BIND_CODE(0x0087fb78, nfs::audio::SpeechModule::UnwindListEntry);
NFS_BIND_CODE(0x0087fb83, nfs::audio::SpeechModule::UnwindPendingEntry);
