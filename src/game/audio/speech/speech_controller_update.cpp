#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/scheduled_speech_event.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "game/audio/speech/speech_controller.h"

#include "core/hook.h"
#include "game/audio/streams/sound_stream_channel.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"


namespace nfs::audio {

// The native 32-byte local area. Status may publish all three probe words.
// BankLevel, RemoveFirst's out and Erase's out reuse scratch at native S-32.
struct SpeechUpdateFrame {
    volatile unsigned scratch;
    volatile int probe[3];
    volatile int request[2];
    unsigned unk_18[2];
};
static_assert(sizeof(SpeechUpdateFrame) == 0x20);
static_assert(offsetof(SpeechUpdateFrame, probe) == 0x04);
static_assert(offsetof(SpeechUpdateFrame, request) == 0x10);

namespace {
using Word = unsigned __attribute__((may_alias));
unsigned Address(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
unsigned Read(unsigned address) { return *reinterpret_cast<const volatile Word*>(address); }
unsigned char ReadByte(unsigned address) {
    return *reinterpret_cast<const volatile unsigned char*>(address);
}
void Write(unsigned address, unsigned value) {
    *reinterpret_cast<volatile Word*>(address) = value;
}
void WriteByte(unsigned address, unsigned char value) {
    *reinterpret_cast<volatile unsigned char*>(address) = value;
}
SoundStreamBuffer* Reader(SpeechController* owner) {
    return reinterpret_cast<SoundStreamBuffer*>(Read(Address(owner) + 0x2cu) + 4u);
}
using Pick = int NFS_THISCALL(void*, int, int);
using Find = unsigned NFS_THISCALL(void*, int);
using Log = void(void*, unsigned char);
using Remove = void**(void**, void**, void**, void*);
using Erase = unsigned char** NFS_THISCALL(void*, unsigned char**, unsigned char*, unsigned char*);
using GiveBack = void(void*);
using FreeVector = void NFS_THISCALL(void*);

constexpr auto kEnabled = [] { return NFS_ADDR(::nfs::audio::AudioGates().speechEnabled); };
constexpr auto kNow = NFS_DATA_LOCATION(publishedWorldClockTicks);
constexpr auto kLastStamp = NFS_DATA_LOCATION(bss_00993F50);
constexpr auto kPending = NFS_DATA_LOCATION(bss_00993F54);
constexpr auto kSampled = NFS_DATA_LOCATION(bss_00993F58);

unsigned Speakers(SpeechController* owner) { return Address(owner) + 0x78u; }

// Native FILD observes the same cell later exposed as the vector out slot.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned Percentage(volatile unsigned* actual) {
    const void* home = const_cast<const unsigned*>(actual);
    const void* scale = reinterpret_cast<void*>(NFS_AT(sharedSignedFixed15Unit));
    const void* hundred = reinterpret_cast<void*>(NFS_AT(earlySharedFloatHundred));
    unsigned answer;
    asm volatile("mov %[home],%%eax\n\tfildl (%%eax)\n\t"
                 "mov %[scale],%%eax\n\tfmuls (%%eax)\n\t"
                 "mov %[hundred],%%eax\n\tfmuls (%%eax)\n\tcall %P[truncate]"
        : "=a"(answer)
        : [home] "m"(home), [scale] "m"(scale), [hundred] "m"(hundred),
          [truncate] "i"(&::nfs::math::TruncateX87ToInt64)
        : "ecx", "edx", "memory", "cc", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return answer;
}

// Keep ST0 extended until FCOMP32, and preserve FNSTSW's partial AX reply.
// No full prototype for the provider's physical EAX is asserted.
__attribute__((naked, noipa))
unsigned RemainingReply(void*, const float*, unsigned char*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "pushl %%ebx\n\t.cfi_offset 3,-12\n\t"
        "pushl %%esi\n\t.cfi_offset 6,-16\n\t"
        "movl 12(%%ebp),%%esi\n\tmovl 16(%%ebp),%%ebx\n\t"
        "andl $-16,%%esp\n\tsubl $12,%%esp\n\tpushl 8(%%ebp)\n\t"
        "call " NFS_ASM_CODE(7357328) "\n\taddl $16,%%esp\n\t"
        "fcomps (%%esi)\n\tfnstsw %%ax\n\ttestb $5,%%ah\n\tsetnp (%%ebx)\n\t"
        "leal -8(%%ebp),%%esp\n\tpopl %%esi\n\t.cfi_restore 6\n\t"
        "popl %%ebx\n\t.cfi_restore 3\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_restore 5\n\t"
        ".cfi_def_cfa 4,4\n\tret" ::: "memory");
}
} // namespace

void SpeechController::PublishEventLevel(SpeechUpdateFrame& frame) {
    const unsigned owner = Address(this);
    int azimuth = 0;
    if ((Read(owner + 0x28u) & 0x20u) != 0) {
        Write(Read(Read(owner + 0x44u) + 0x0cu) + 8u, 0x7fffu);
        azimuth = CodeAt<Pick>(0x004eb7d0u)(
            reinterpret_cast<void*>(Read(owner + 0x44u)), 0, 3);
    } else {
        Write(Read(Read(owner + 0x44u) + 0x0cu) + 8u, 0);
    }
    Reader(this)->SetAzimuth(azimuth);

    const short kind = *reinterpret_cast<const volatile short*>(owner + 0x94u);
    const unsigned level = static_cast<unsigned>(BankLevel(kind));
    // Picker and channel are fresh after the callback; scratch stays shared.
    const unsigned channel = Read(Read(owner + 0x44u) + 0x0cu);
    frame.scratch = level;
    Write(channel + 0x0cu, Read(owner + 0x90u));
    const unsigned percent = ReadByte(owner + 4u) != 0 ? Percentage(&frame.scratch) : 0;
    Reader(this)->SetVolume(__builtin_bit_cast(int, percent), 0);
}

unsigned SpeechController::SpeakerCount() const {
    const auto& state = *static_cast<const volatile SpeechController*>(this);
    const auto first = reinterpret_cast<unsigned>(state.vectorFirst);
    if (first == 0) return 0;
    const auto bytes = reinterpret_cast<unsigned>(state.vectorCurrent) - first;
    return static_cast<unsigned>(__builtin_bit_cast(int, bytes) >> 2);
}

unsigned SpeechController::DiscardSpentSpeakers(SpeechUpdateFrame& frame) {
    void* const vector = reinterpret_cast<void*>(Speakers(this));
    const unsigned count = SpeakerCount();
    if (count == 0) return count;
    const unsigned owner = Address(this);
    const unsigned end = Read(owner + 0x80u);
    const unsigned first = Read(owner + 0x7cu);
    // No prezero: native reuses the existing scratch/level DWORD as out.
    CodeAt<Remove>(0x00708e60u)(
        reinterpret_cast<void**>(const_cast<unsigned*>(&frame.scratch)),
        reinterpret_cast<void**>(first), reinterpret_cast<void**>(end),
        CodeAddress<void*>(0x0070e680u));
    const unsigned freshEnd = Read(owner + 0x80u);
    const unsigned cut = frame.scratch;
    return Address(CodeAt<Erase>(0x0070ae00u)(
        vector, reinterpret_cast<unsigned char**>(const_cast<unsigned*>(&frame.scratch)),
        reinterpret_cast<unsigned char*>(cut), reinterpret_cast<unsigned char*>(freshEnd)));
}

unsigned SpeechController::UpdatePendingRequest(SpeechUpdateFrame& frame, int observed) {
    const unsigned owner = Address(this);
    Write(owner + 0x28u, Read(owner + 0x28u) | 8u);
    // Native loads ECX=stream+4 here; RequestStatus's existing stdcall
    // adapter does not consume ECX, but the volatile owner read still occurs.
    (void)Reader(this);
    Write(NFS_LOCATION_ADDRESS(kPending), static_cast<unsigned>(observed));
    if (SoundStreamBuffer::RequestStatus(
            frame.probe[1], reinterpret_cast<int>(const_cast<int*>(frame.request))) >= 0) {
        unsigned found = 0;
        if (SpeakerCount() != 0) {
            found = CodeAt<Find>(0x007075c0u)(
                reinterpret_cast<void*>(owner + 0x74u), frame.probe[1]);
        }
        switch (static_cast<unsigned>(frame.request[0])) {
        case 0:
        case 1: {
            const unsigned flags = Read(owner + 0x28u);
            const unsigned channel = Read(Read(owner + 0x44u) + 0x0cu);
            Write(channel + 8u, (flags & 0x20u) != 0 ? 0x7fffu : 0u);
            break;
        }
        case 2: {
            const unsigned stamp = static_cast<unsigned>(frame.request[1]);
            const unsigned previous = Read(NFS_LOCATION_ADDRESS(kLastStamp));
            const unsigned elapsed = Read(owner + 0x8cu) + (stamp - previous);
            Write(NFS_LOCATION_ADDRESS(kLastStamp), stamp);
            Write(owner + 0x8cu, elapsed);
            if (elapsed > 0xbb8u && (Read(owner + 0x28u) & 0x10u) == 0) {
                CodeAt<Log>(0x00712bf0u)(reinterpret_cast<void*>(Read(owner + 0x88u)), 0);
                Write(owner + 0x28u, Read(owner + 0x28u) | 0x10u);
            }
            PublishEventLevel(frame);
            Advance();
            break;
        }
        case 3:
            if (found != 0) {
                Write(found + 0x24u, Read(NFS_LOCATION_ADDRESS(kNow)));
                WriteByte(found + 0x18u, 0);
            }
            Write(NFS_LOCATION_ADDRESS(kLastStamp), 0);
            break;
        default:
            break;
        }
    }
    const unsigned reply = DiscardSpentSpeakers(frame);
    Write(owner + 0x40u, Read(NFS_LOCATION_ADDRESS(kNow)));
    return reply;
}

unsigned SpeechController::RetireEvent(void* event) {
    const unsigned owner = Address(this);
    ::nfs::audio::ScheduledSpeechEvent::ReleaseAndUnregister(event);
    CodeAt<GiveBack>(0x004b1ce0u)(event);
    Write(owner + 0x88u, 0);
    void* const vector = reinterpret_cast<void*>(Speakers(this));
    unsigned index = 0;
    if (SpeakerCount() != 0) {
        do {
            const unsigned first = Read(owner + 0x7cu);
            WriteByte(Read(first + index * 4u) + 0x18u, 0);
            ++index;
        } while (index < SpeakerCount());
    }
    CodeAt<FreeVector>(0x0070ae40u)(vector);
    const unsigned flags = Read(owner + 0x28u) & ~0xcu;
    Write(owner + 0x28u, flags);
    return flags;
}

unsigned SpeechController::Update() {
    const unsigned owner = Address(this);
    const unsigned shifted = Read(owner + 0x28u) >> 1;
    if ((shifted & 1u) != 0) return shifted;
    Prestep();

    const unsigned stream = Read(owner + 0x2cu);
    if (stream == 0) return stream;
    if (Read(NFS_LOCATION_ADDRESS(kEnabled)) == 0) return stream;
    const unsigned picker = Read(owner + 0x44u);
    if (picker == 0) return stream;
    void* const request = reinterpret_cast<void*>(
        static_cast<unsigned>(CodeAt<Pick>(0x004eb7d0u)(reinterpret_cast<void*>(picker), 0x0c, 2)));
    Reader(this)->sub_004B2420(request);

    SpeechUpdateFrame frame;
    Reader(this)->ReadStatus(const_cast<int*>(frame.probe));
    const unsigned char sampled = ReadByte(NFS_LOCATION_ADDRESS(kSampled));
    const int observed = frame.probe[0];
    if ((sampled & 1u) == 0) {
        Write(NFS_LOCATION_ADDRESS(kSampled), Read(NFS_LOCATION_ADDRESS(kSampled)) | 1u);
        Write(NFS_LOCATION_ADDRESS(kPending), static_cast<unsigned>(observed));
    }
    if (observed > 0) return UpdatePendingRequest(frame, observed);
    if (observed != 0) return static_cast<unsigned>(observed);
    if (__builtin_bit_cast(int, Read(NFS_LOCATION_ADDRESS(kPending))) <= 0) return Advance();

    const unsigned event = Read(owner + 0x88u);
    if (event == 0) {
        const unsigned flags = Read(owner + 0x28u) & ~0xcu;
        Write(NFS_LOCATION_ADDRESS(kPending), 0);
        Write(owner + 0x28u, flags);
        return flags;
    }
    if (Read(event + 0x18u) == 0) {
        Write(event + 0x18u, Read(NFS_LOCATION_ADDRESS(kNow)));
        if ((Read(owner + 0x28u) & 0x10u) == 0) {
            CodeAt<Log>(0x00712bf0u)(reinterpret_cast<void*>(Read(owner + 0x88u)), 0);
            Write(owner + 0x28u, Read(owner + 0x28u) | 0x10u);
        }
        CodeAt<Log>(0x00712bf0u)(reinterpret_cast<void*>(Read(owner + 0x88u)), 1);
        PlayStitch(1u);
    }

    unsigned char expired;
    const unsigned reply = RemainingReply(
        reinterpret_cast<void*>(Read(owner + 0x88u)),
        reinterpret_cast<const float*>(NFS_AT(sharedFloatZero)), &expired);
    if (expired != 0) {
        const unsigned now = Read(NFS_LOCATION_ADDRESS(kNow));
        const unsigned pending = static_cast<unsigned>(frame.probe[0]);
        Write(owner + 0x40u, now);
        const unsigned current = Read(owner + 0x88u);
        Write(NFS_LOCATION_ADDRESS(kPending), pending);
        if (current == 0) return reply;
        return RetireEvent(reinterpret_cast<void*>(current));
    }
    Write(owner + 0x28u, Read(owner + 0x28u) | 0xcu);
    return Advance();
}

unsigned NFS_THISCALL SpeechController::UpdateEntry(SpeechController* self) {
    return self->Update();
}
} // namespace nfs::audio

NFS_BIND_CODE(0x0071dff0, nfs::audio::SpeechController::UpdateEntry);
NFS_DIAGNOSTIC_CODE(0x0071dff0, nfs::audio::SpeechController::UpdateEntry);
