#include "game/audio/nis/nis_audio_cues.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/audio/speech/speech_manager.h"
#include "game/audio/streams/sfxobj_nisstream.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
void* NFS_STDCALL Lookup_4aeaa0(unsigned);
void ReleaseVectorTable_70e570();
void* Slot_6ff2d0(int);

namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
using ModuleEvent = void NFS_THISCALL(void*);

// Keep the three pending playback words before the late original hash read.
__attribute__((naked, noipa))
void PlayIncomingHash(SFXObj_NISStream*, const volatile unsigned*, unsigned) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\t"
        "mov 8(%%ebp),%%ecx\n\tmov 16(%%ebp),%%eax\n\t"
        "push $0\n\tpush $1\n\tpush %%eax\n\t"
        "mov 12(%%ebp),%%edx\n\tmov (%%edx),%%eax\n\tpush %%eax\n\tcall %P[play]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret\n\t"
        : : [play] "i"(&SFXObj_NISStream::RequestPlayback));
}
}

void SpeechManager::PlayEventIncoming(const volatile unsigned* hash,
                                     const volatile int* variant) {
    if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0) return;
    if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().streamedAudioMask)) == 0) return;

    auto* object = static_cast<SFXObj_NISStream*>(Lookup_4aeaa0(0x40000050u));
    const int heldVariant = *variant; // Native reads S8 only after lookup.
    if (heldVariant == -1) {
        const unsigned current = NisAudioCues().currentCueKey;
        if (current != 0x0d0e5a9du && current != 0xcbff6594u) {
            SFXObj_NISStream::RequestPlayback(object, current, ~0u, 1, 0);
        }
    } else if (Global<unsigned char>(NFS_AT(data_008EFD80)) != 0) {
        PlayIncomingHash(object, hash, static_cast<unsigned>(heldVariant));
    } else {
        SFXObj_NISStream::StopPlayback();
    }
    ReleaseVectorTable_70e570();
    void* const module = Slot_6ff2d0(1);
    if (module != nullptr) {
        auto* table = *reinterpret_cast<ModuleEvent***>(module);
        (*reinterpret_cast<ModuleEvent**>(reinterpret_cast<unsigned char*>(table) + 0x48))(module);
    }
}

void SpeechManager::PlayEvent(unsigned hash, int variant) {
    volatile unsigned hashHome = hash;
    volatile int variantHome = variant;
    PlayEventIncoming(&hashHome, &variantHome);
}

void NFS_STDCALL SpeechManager::PlayEventEntry(unsigned, int) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "and $-16,%%esp\n\tsub $8,%%esp\n\t"
        "lea 12(%%ebp),%%eax\n\tpush %%eax\n\t"
        "lea 8(%%ebp),%%eax\n\tpush %%eax\n\tcall %P[play]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret $8\n\t"
        : : [play] "i"(&SpeechManager::PlayEventIncoming));
}
}

NFS_BIND_CODE(0x004b8c80, nfs::audio::SpeechManager::PlayEventEntry);
NFS_DIAGNOSTIC_CODE(0x004b8c80, nfs::audio::SpeechManager::PlayEventEntry);
