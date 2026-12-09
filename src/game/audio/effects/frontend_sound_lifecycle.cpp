#include "game/audio/effects/frontend_sound.h"
#include "core/original.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
int NFS_THISCALL Guarded_831782(void* self);
int RegisterUnderMutex(void* block);
namespace {
using RawWord __attribute__((may_alias)) = unsigned;
using RawPointer __attribute__((may_alias)) = void*;

void StoreWord(volatile float& field, unsigned word) {
    *reinterpret_cast<volatile RawWord*>(&field) = word;
}
}  // namespace

void FrontEndSound::Initialize() {
    auto& sound = *static_cast<volatile FrontEndSound*>(this);
    sound.vtable = NFS_AT_INT(rdata_00896F80);
    // Reset_4b0280 and its no-op element destructor cannot throw. Keep the
    // vector constructor's seven stores without touching each line's padding.
    for (auto& ramp : sound.ramps) {
        StoreWord(ramp.value, 0);
        StoreWord(ramp.elapsed, 0);
        StoreWord(ramp.from, 0);
        StoreWord(ramp.to, 0);
        StoreWord(ramp.duration, 0);
        ramp.shape = 0;
        ramp.complete = 1;
    }
    for (unsigned group = 0; group != 2; ++group) {
        for (unsigned part = 0; part != 3; ++part) {
            const unsigned index = group * 3 + part;
            auto& ramp = sound.ramps[index];
            sound.unk_2c[index] = 0;
            StoreWord(ramp.duration, 0x3dcccccdu);
            StoreWord(ramp.to, 0x3f800000u);
            StoreWord(ramp.from, 0x3f800000u);
            ramp.shape = 0;
            ramp.complete = 0;
            StoreWord(ramp.value, 0x3f800000u);
            StoreWord(ramp.elapsed, 0);
            sound.unk_ec[index] = 0;
        }
        sound.unk_f4[group] = -1;
    }
    sound.source = nullptr;
    for (unsigned slot = 0; slot != 4; ++slot) {
        sound.hydraulicsVoices[slot] = nullptr;
        sound.bounceVoices[slot] = nullptr;
    }
    sound.persistentVoice = nullptr;
}

void FrontEndSound::ReleaseVoice(void* voice) {
    void* const inner = *static_cast<RawPointer const volatile*>(voice);
    if (inner != nullptr) {
        Guarded_831782(inner);
    }
    RegisterUnderMutex(voice);
}

void FrontEndSound::DestroyRamps(FrontEndSound*) {
    // Every native element destructor is the empty 4b02a0 entry. There are
    // no member resources or stores in this completed array's cleanup.
}

struct FrontEndSound::Destruction {
    FrontEndSound* sound;
    volatile bool rampsPending;
};

void FrontEndSound::DestroyVoices(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    auto& sound = *static_cast<volatile FrontEndSound*>(work.sound);
    for (unsigned slot = 0; slot != 4; ++slot) {
        void* const first = sound.hydraulicsVoices[slot];
        if (first != nullptr) {
            ReleaseVoice(first);
        }
        // Native 4b93ea reloads this same slot after the callback.
        void* const again = sound.hydraulicsVoices[slot];
        sound.bounceVoices[slot] = nullptr;
        if (again != nullptr) {
            ReleaseVoice(again);
        }
        sound.hydraulicsVoices[slot] = nullptr;
    }
    void* const last = sound.persistentVoice;
    if (last != nullptr) {
        ReleaseVoice(last);
    }
    sound.persistentVoice = nullptr;
    work.rampsPending = false;
    DestroyRamps(work.sound);
}

void FrontEndSound::UnwindRamps(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    if (work.rampsPending) {
        work.rampsPending = false;
        DestroyRamps(work.sound);
    }
}

void FrontEndSound::Destroy() {
    static_cast<volatile FrontEndSound*>(this)->vtable =
        NFS_AT_INT(rdata_00896F80);
    Destruction work{this, true};
    platform::RunWithRuntimeCleanup(DestroyVoices, UnwindRamps, &work);
}

FrontEndSound* FrontEndSound::Delete(
    FrontEndSound* sound, const volatile unsigned char& flags) {
    sound->Destroy();
    if ((flags & 1u) != 0) {
        memory::runtime::Release(sound);
    }
    return sound;
}

void FrontEndSound::SetSource(unsigned sourceWord, unsigned kind) {
    if (kind == 7) {
        static_cast<volatile FrontEndSound*>(this)->source =
            reinterpret_cast<void*>(sourceWord);
    }
}

void FrontEndSound::Start() {}
unsigned FrontEndSound::sub_004af800(unsigned) { return 0; }
}  // namespace nfs::audio
