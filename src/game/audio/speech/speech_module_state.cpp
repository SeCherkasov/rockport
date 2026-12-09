#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/speech_module.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/math/scalar/integer_conversion_x87.h"

#include "core/hook.h"
#include "game/audio/legacy/audiomem.h"
#include "game/audio/streams/sfxobj_nisstream.h"
#include "game/audio/streams/sound_stream_channel.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
int NFS_THISCALL Parameter_4eb7d0(void*, int, unsigned);
namespace {
using Word = unsigned __attribute__((may_alias));
using Half = unsigned short __attribute__((may_alias));
unsigned Address(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
unsigned Read(unsigned address) { return *reinterpret_cast<const volatile Word*>(address); }
unsigned short ReadHalf(unsigned address) { return *reinterpret_cast<const volatile Half*>(address); }
unsigned char ReadByte(unsigned address) { return *reinterpret_cast<const volatile unsigned char*>(address); }
void Write(unsigned address, unsigned value) { *reinterpret_cast<volatile Word*>(address) = value; }
void WriteHalf(unsigned address, unsigned short value) { *reinterpret_cast<volatile Half*>(address) = value; }
void WriteByte(unsigned address, unsigned char value) { *reinterpret_cast<volatile unsigned char*>(address) = value; }
int Signed(unsigned word) { return __builtin_bit_cast(int, word); }
SoundStreamBuffer* Buffer(unsigned module) {
    return reinterpret_cast<SoundStreamBuffer*>(Read(module + 0x2cu) + 4u);
}

// FLD32/FMUL32 reaches the existing raw _ftol with its extended operand.
// Only the low word is subtracted; no intermediate float rounding is added.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned CountdownStep() {
    const void* delta = reinterpret_cast<void*>(NFS_AT(bss_009142D8));
    const void* scale = reinterpret_cast<void*>(NFS_AT(sharedMillisecondsPerSecond));
    unsigned result;
    asm volatile("mov %[delta],%%eax\n\tflds (%%eax)\n\t"
                 "mov %[scale],%%eax\n\tfmuls (%%eax)\n\tcall %P[truncate]"
        : "=a"(result)
        : [delta] "m"(delta), [scale] "m"(scale),
          [truncate] "i"(&::nfs::math::TruncateX87ToInt64)
        : "ecx", "edx", "memory", "cc", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}

// The native completion has no stack arguments and is called through ECX.
void Notify(unsigned callback) {
    asm volatile("call *%%ecx"
        : "+c"(callback) :
        : "eax", "edx", "memory", "cc", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
}
}

void SpeechModule::UpdateStreamState() {
    const unsigned module = Address(this);
    const int state = Signed(Read(module + 0x84u));
    if (state < 0) return;
    if (Read(static_cast<int>(NFS_ADDR(::nfs::audio::AudioGates().speechModuleEnabled))) == 0) return;

    if (state == 5) {
        const unsigned owner = Read(module + 0x48u);
        if (owner != 0) {
            const int figure = Parameter_4eb7d0(reinterpret_cast<void*>(owner),
                Signed(Read(owner + 0x544u)), 0);
            Buffer(module)->SetVolume(figure >> 8, 1);
            int start = 0;
            if (ReadByte(owner + 0x548u) != 0)
                start = Parameter_4eb7d0(reinterpret_cast<void*>(owner), 0, 3);
            Buffer(module)->SetAzimuth(start);
        }
    } else if (state == 0 || state == 2) {
        const unsigned source = Read(module + 0x4cu);
        if (source != 0) {
            const int figure = Parameter_4eb7d0(reinterpret_cast<void*>(source),
                state == 0 ? 1 : 2, 0);
            Buffer(module)->SetVolume(figure >> 8, 1);
            Buffer(module)->SetAzimuth(0);
        }
    } else {
        Buffer(module)->SetVolume(100, 1);
        Buffer(module)->SetAzimuth(0);
    }

    const unsigned short countdown = ReadHalf(module + 0x8cu);
    unsigned pending = 0;
    bool release = false;
    bool knownEmpty = false;
    if (countdown != 0xffffu) {
        const unsigned step = CountdownStep();
        const unsigned short left = static_cast<unsigned short>(countdown - step);
        WriteHalf(module + 0x8cu, left);
        if (__builtin_bit_cast(short, left) < 0) {
            pending = Read(module + 0x7cu);
            WriteHalf(module + 0x8cu, 0);
            release = true;
        }
    } else if (Buffer(module)->Buffered() > 0) {
        if (Read(module + 0x7cu) == 0) {
            // Native uses this comparison's flags to skip the later reload.
            knownEmpty = true;
        } else {
            const unsigned callback = Read(module + 0x80u);
            WriteByte(module + 0x50u, 1);
            if (callback != 0) {
                const int current = Signed(Read(module + 0x84u));
                if (current >= 0 && (current <= 2 || current == 5) &&
                    __builtin_bit_cast(short, ReadHalf(module + 0x8cu)) <= 0)
                    Notify(callback);
            }
            pending = Read(module + 0x7cu);
            Write(module + 0x80u, 0);
            release = true;
        }
    }
    if (release) {
        AudioFree(kPool, reinterpret_cast<void*>(pending));
        Write(module + 0x7cu, 0);
    }
    if (!knownEmpty && Read(module + 0x7cu) != 0) return;
    if (Buffer(module)->IsPlaying()) return;
    const unsigned source = Read(module + 0x4cu);
    Write(module + 0x84u, 0xffffffffu);
    if (source != 0)
        SFXObj_NISStream::FinishRequest(reinterpret_cast<SFXObj_NISStream*>(source));
    Write(module + 0x40u, Read(NFS_AT_INT(publishedWorldClockTicks)));
}

void NFS_THISCALL SpeechModule::UpdateStreamStateEntry(SpeechModule* self) {
    self->UpdateStreamState();
}
}

NFS_BIND_CODE(0x006ffe00, nfs::audio::SpeechModule::UpdateStreamStateEntry);
NFS_DIAGNOSTIC_CODE(0x006ffe00, nfs::audio::SpeechModule::UpdateStreamStateEntry);
