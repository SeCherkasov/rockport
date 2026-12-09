#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/scheduled_speech_event.h"
#include "game/audio/state/audio_resource_names.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "game/audio/speech/speech_controller.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/legacy/speech_speechhashidmap.h"
#include "game/audio/streams/sound_stream_channel.h"
#include "game/memory/byte_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs { unsigned HashString(const char*); }
namespace nfs::frontend { void NFS_THISCALL Hermes_Message_Deliver(void*); }
namespace nfs::message {
unsigned* MNotifyCellCallComplete__GetKind(unsigned*);
unsigned* MNotifyCellCallStarted__GetKind(unsigned*);
unsigned* MNotifySpeechStatus__GetKind(unsigned*);
}
namespace nfs::attrib { void* AdvanceQueue_711950(); }
namespace nfs::audio { void ReleaseFromGlobal_4b1ce0(void*); }

namespace nfs::audio {
namespace {
using Word = unsigned __attribute__((may_alias));
using Half = unsigned short __attribute__((may_alias));
unsigned Address(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
unsigned Read(unsigned address) { return *reinterpret_cast<const volatile Word*>(address); }
unsigned char ReadByte(unsigned address) {
    return *reinterpret_cast<const volatile unsigned char*>(address);
}
void Write(unsigned address, unsigned value) { *reinterpret_cast<volatile Word*>(address) = value; }
void WriteByte(unsigned address, unsigned char value) {
    *reinterpret_cast<volatile unsigned char*>(address) = value;
}
void WriteHalf(unsigned address, unsigned short value) {
    *reinterpret_cast<volatile Half*>(address) = value;
}
const unsigned char* Attribute(attrib::CollectionHandle* instance, unsigned key) {
    using Get = const unsigned char* NFS_THISCALL(void*, unsigned, int);
    const unsigned char* value = CodeAt<Get>(0x00454810u)(instance, key, 0);
    if (value == nullptr)
        value = CodeAt<const unsigned char*(int)>(0x006269b0u)(1);
    return value;
}

// Native FILD uses the original S4 after its DWORD level publication.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned ConvertLevel(volatile unsigned* actual) {
    const void* home = const_cast<const unsigned*>(actual);
    const void* scale = reinterpret_cast<void*>(NFS_AT(earlySharedFloat0p1));
    const void* maximum = reinterpret_cast<void*>(NFS_AT(rdata_008969BC));
    unsigned answer;
    asm volatile("mov %[home],%%eax\n\tfildl (%%eax)\n\t"
                 "mov %[scale],%%eax\n\tfmuls (%%eax)\n\t"
                 "mov %[maximum],%%eax\n\tfmuls (%%eax)\n\tcall %P[truncate]"
        : "=a"(answer)
        : [home] "m"(home), [scale] "m"(scale), [maximum] "m"(maximum),
          [truncate] "i"(&::nfs::math::TruncateX87ToInt64)
        : "ecx", "edx", "memory", "cc", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return answer;
}

// The channel cell exists before GetKind and remains Post's actual S4.
// The original publishes this cell's address into its scratch/request home.
__attribute__((naked, noipa))
void PostCellStarted(unsigned*, volatile unsigned*) {
    asm volatile(
        "pushl %%ebp\n\tmovl %%esp,%%ebp\n\t"
        "pushl %%ebx\n\tpushl %%esi\n\tpushl %%edi\n\t"
        "movl 8(%%ebp),%%ebx\n\tmovl 12(%%ebp),%%esi\n\t"
        "andl $-16,%%esp\n\tsubl $12,%%esp\n\t"
        "pushl $0x20d60dbf\n\tmovl %%esp,(%%esi)\n\t"
        "subl $12,%%esp\n\tpushl %%esi\n\tcall %P[kind]\n\taddl $16,%%esp\n\t"
        "movl (%%esi),%%eax\n\tmovl %%eax,(%%ebx)\n\t"
        "movl $0,4(%%ebx)\n\tmovl $0x10,8(%%ebx)\n\tmovl $0,12(%%ebx)\n\t"
        "movl %%ebx,%%ecx\n\tcall " NFS_ASM_CODE(6638320) "\n\t"
        "leal -12(%%ebp),%%esp\n\tpopl %%edi\n\tpopl %%esi\n\tpopl %%ebx\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\tret"
        : : [kind] "i"(&message::MNotifyCellCallStarted__GetKind));
}

struct RequestWork {
    SpeechController* controller;
    void* request;
    volatile unsigned* actual;
    attrib::CollectionHandle instance;
    unsigned message[5];
    bool levelEnabled;
    volatile bool pending;
};

void SpeechStatus(RequestWork& work, unsigned id) {
    message::MNotifySpeechStatus__GetKind(const_cast<unsigned*>(work.actual));
    work.message[0] = work.actual[0];
    work.message[1] = id;
    work.message[2] = 0x14;
    work.message[3] = 0;
    work.message[4] = Address(work.request);
    frontend::Hermes_Message_Deliver(work.message);
}
void ReleaseInstance(void* payload) {
    auto& work = *static_cast<RequestWork*>(payload);
    if (!work.pending) return;
    work.pending = false;
    attrib::HandleRelease(&work.instance);
}

void StartRequestBody(void* payload) {
    auto& work = *static_cast<RequestWork*>(payload);
    const unsigned controller = Address(work.controller);
    // EBP holds the request while the actual incoming S4 becomes scratch.
    unsigned request = Address(work.request);
    if (work.levelEnabled) {
        work.actual[0] = *Attribute(&work.instance, 0xfe3254eau);
        Write(controller + 0x90u, ConvertLevel(work.actual));
    }

    const unsigned started = HashString(::nfs::audio::resource_names::PlayStart());
    SpeechStatus(work, started);
    if (Read(request + 8u) == 0xccu) PostCellStarted(work.message, work.actual);

    const bool fullLevel = *Attribute(&work.instance, 0x4d663bfcu) != 0;
    const unsigned firstFlags = Read(controller + 0x28u);
    Write(controller + 0x28u, fullLevel ? firstFlags | 0x20u : firstFlags & ~0x20u);
    const bool special = *Attribute(&work.instance, 0x2976b959u) != 0;
    const unsigned secondFlags = Read(controller + 0x28u);
    Write(controller + 0x28u, special ? secondFlags | 0x400u : secondFlags & ~0x400u);

    const unsigned firstCount = ReadByte(request + 0x38u);
    WriteByte(Address(const_cast<unsigned*>(work.actual)), 0);
    unsigned index = 0;
    unsigned slot;
    if (firstCount != 0) {
        do {
            const unsigned line = Read(request + 0x1cu + index * 4u);
            slot = line;
            if (line == 0 || (ReadByte(line + 0x19u) != 0 &&
                             Read(line + 0x40u) != 0x6c484353u)) {
                const unsigned home = Address(const_cast<unsigned*>(work.actual));
                WriteByte(home, static_cast<unsigned char>(ReadByte(home) + 1u));
            } else {
                Write(line + 0x20u, Read(NFS_AT_INT(publishedWorldClockTicks)));
                WriteByte(line + 0x18u, 1);
                using Queue = void NFS_THISCALL(void*, unsigned*);
                CodeAt<Queue>(0x00713600u)(reinterpret_cast<void*>(controller + 0x78u), &slot);
                if (ReadByte(line + 0x19u) != 0) {
                    auto* buffer = reinterpret_cast<SoundStreamBuffer*>(Read(controller + 0x2cu) + 4u);
                    Write(line + 0x14u, buffer->Seek(0, static_cast<int>(line + 0x40u), 0, 0));
                } else {
                    const unsigned id = Read(line + 0x28u);
                    using Stream = void* NFS_THISCALL(void*);
                    auto* getStream = reinterpret_cast<Stream*>(Read(Read(controller) + 0x24u));
                    const void* stream = getStream(work.controller);
                    auto* channel = reinterpret_cast<SoundStreamChannel*>(Read(controller + 0x2cu));
                    Write(line + 0x14u, channel->AddRequest(static_cast<const char*>(stream), id, 0));
                }
                Write(controller + 0x28u, Read(controller + 0x28u) | 8u);
            }
            ++index;
        } while (static_cast<short>(index) < static_cast<int>(ReadByte(request + 0x38u)));
    }

    const unsigned flags = Read(controller + 0x28u) & ~0x10u;
    const unsigned char left = ReadByte(Address(const_cast<unsigned*>(work.actual)));
    Write(controller + 0x8cu, 0); // Native DWORD, not WORD.
    Write(controller + 0x28u, flags);
    if (left != 0) {
        SpeechStatus(work, 0x20d60dbfu);
        if (Read(request + 8u) == 0xccu) {
            message::MNotifyCellCallComplete__GetKind(const_cast<unsigned*>(work.actual));
            work.message[0] = work.actual[0];
            work.message[1] = 0x20d60dbfu;
            work.message[2] = 0x10;
            work.message[3] = 0;
            frontend::Hermes_Message_Deliver(work.message);
        }
        ::nfs::audio::ScheduledSpeechEvent::ReleaseAndUnregister(reinterpret_cast<void*>(request));
        ReleaseFromGlobal_4b1ce0(reinterpret_cast<void*>(request));
        request = 0;
    }

    Write(controller + 0x88u, request);
    if (request != 0) {
        const unsigned begin = Read(NFS_AT_INT(bss_009933BC, 4));
        const unsigned end = Read(NFS_AT_INT(bss_009933BC, 8));
        for (unsigned at = begin; at != end; at += 4u) {
            if (Read(at) == request) {
                const unsigned next = at + 4u;
                memory::Copy(reinterpret_cast<void*>(at), reinterpret_cast<void*>(next),
                             (end - next) & ~3u);
                const unsigned freshEnd = Read(NFS_AT_INT(bss_009933BC, 8));
                Write(NFS_AT_INT(bss_009933BC, 8), freshEnd - 4u);
                break;
            }
        }
    }
    const unsigned current = Read(controller + 0x88u);
    WriteHalf(controller + 0x94u, 0);
    if (current != 0) {
        const unsigned sample = Read(current + 0xcu);
        if (sample != 0) {
            using Length = short NFS_THISCALL(void*);
            auto* length = reinterpret_cast<Length*>(Read(Read(sample) + 0x30u));
            WriteHalf(controller + 0x94u, static_cast<unsigned short>(
                length(reinterpret_cast<void*>(sample))));
        }
    }
    // Native disarms state0 before the normal HandleRelease call.
    work.pending = false;
}
} // namespace

unsigned SpeechController::StartRequest(void* request) {
    volatile unsigned actual = Address(request);
    return StartRequestIncoming(this, &actual);
}
unsigned SpeechController::StartRequestEntry(SpeechController*, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
                 "call %P[incoming]\n\tleal 8(%%esp),%%esp\n\tret $4"
        : : [incoming] "i"(&SpeechController::StartRequestIncoming));
}
unsigned SpeechController::StartRequestIncoming(SpeechController* self, volatile unsigned* actual) {
    RequestWork work;
    work.controller = self;
    work.request = reinterpret_cast<void*>(actual[0]);
    work.actual = actual;
    attrib::CollectionHandle::BindSpeech(&work.instance,
        attrib::SpeechHashIDMap::Lookup(Read(Address(work.request) + 8u)));
    // Native checks +44 before it arms collection credit at 714751.
    work.levelEnabled = Read(Address(self) + 0x44u) != 0;
    work.pending = true;
    platform::RunWithRuntimeCleanup(StartRequestBody, ReleaseInstance, &work);
    return attrib::HandleReleaseWithReply(&work.instance);
}

unsigned SpeechController::Advance() {
    void* const entry = attrib::AdvanceQueue_711950();
    if (entry == nullptr) return 0;
    if (ReadByte(Address(entry) + 0x3bu) > 100u) {
        using Preempt = void NFS_THISCALL(void*);
        auto* preempt = reinterpret_cast<Preempt*>(Read(Read(Address(this)) + 0x48u));
        preempt(this);
    } else {
        const unsigned shiftedFlags = Read(Address(this) + 0x28u) >> 3;
        if ((shiftedFlags & 1u) != 0) return shiftedFlags;
    }
    StartRequest(entry);
    return PlayStitch(0u);
}
unsigned NFS_THISCALL SpeechController::AdvanceEntry(SpeechController* self) {
    return self->Advance();
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00714710, nfs::audio::SpeechController::StartRequestEntry);
NFS_DIAGNOSTIC_CODE(0x00714710, nfs::audio::SpeechController::StartRequestEntry);
NFS_BIND_CODE(0x00716e30, nfs::audio::SpeechController::AdvanceEntry);
NFS_DIAGNOSTIC_CODE(0x00716e30, nfs::audio::SpeechController::AdvanceEntry);
