#include "game/audio/speech/speech_module.h"
#include "game/audio/state/audio_feature_gates.h"

#include "core/hook.h"
#include "game/audio/legacy/audiomem.h"
#include "game/audio/runtime/audio_runtime_session.h"
#include "game/audio/streams/sfxobj_nisstream.h"
#include "game/audio/streams/sound_stream_channel.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
int NFS_THISCALL AddToStrmReq_4baa70(void*, const char*, unsigned, unsigned);
namespace {
using Word = unsigned __attribute__((may_alias));
unsigned Address(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
unsigned Read(unsigned address) { return *reinterpret_cast<const volatile Word*>(address); }
void Write(unsigned address, unsigned value) { *reinterpret_cast<volatile Word*>(address) = value; }
void ClearByte(unsigned address) { *reinterpret_cast<volatile unsigned char*>(address) = 0; }
SoundStreamBuffer* Buffer(unsigned module) {
    return reinterpret_cast<SoundStreamBuffer*>(Read(module + 0x2cu) + 4u);
}
unsigned WithLowByte(unsigned word, unsigned byte) { return (word & 0xffffff00u) | byte; }

// Capture the existing void provider's physical EAX, without assigning it a new
// C++ return type. AudioFree remains the provider boundary (native 0x004AC0E0).
unsigned FreeReply(void* block) {
    AudioPool* pool = kPool;
    unsigned reply;
    asm volatile("push %%edx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[target]\n\t"
                 ".cfi_adjust_cfa_offset -4"
        : "=a"(reply), "+c"(pool), "+d"(block)
        : [target] "i"(&AudioFree)
        : "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return reply;
}

// The two pending AddRequest words already exist when the TC0 name virtual is
// entered. Preserve that physical packet, then fetch the channel after it.
int QueueWithName(SpeechModule* module, unsigned offset) {
    int reply;
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "mov %%eax,%%esi\n\tpush $-1\n\tpush %%edx\n\t"
                 ".cfi_adjust_cfa_offset 8\n\t"
                 "mov (%%esi),%%edx\n\tmov %%esi,%%ecx\n\tcall *0x24(%%edx)\n\t"
                 "mov 0x2c(%%esi),%%ecx\n\tpush %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %c[target]\n\t"
                 ".cfi_adjust_cfa_offset -12\n\tpop %%esi\n\t"
                 ".cfi_adjust_cfa_offset -4"
        : "=a"(reply), "+d"(offset)
        : "0"(module), [target] "i"(&AddToStrmReq_4baa70)
        : "ecx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return reply;
}
} // namespace

unsigned SpeechModule::RequestStream(int state, unsigned completion) {
    volatile unsigned actual[2] = {__builtin_bit_cast(unsigned, state), completion};
    return RequestIncoming(this, actual);
}

unsigned SpeechModule::RequestIncoming(SpeechModule* self, volatile unsigned* actual) {
    const unsigned module = Address(self);
    const unsigned pending = Read(module + 0x7cu);
    const int state = __builtin_bit_cast(int, actual[0]);
    if (pending != 0) {
        if (state > 2) return WithLowByte(pending, 1);
        // 0x004B2580 is already bound to the same Stop provider as 0x004B2210.
        Buffer(module)->Stop();
        AudioFree(kPool, reinterpret_cast<void*>(Read(module + 0x7cu)));
        Write(module + 0x7cu, 0);
    }
    if (Buffer(module)->IsPlaying() && (state == 0 || state == 5)) {
        if (state != 2) Buffer(module)->Stop();
        if (state == 5) {
            const unsigned stream = Read(module + 0x4cu);
            if (stream != 0) SFXObj_NISStream::FinishRequest(
                reinterpret_cast<SFXObj_NISStream*>(stream));
        }
    }
    const unsigned completion = actual[1];
    Write(module + 0x80u, completion);
    Write(module + 0x7cu, 0);
    Write(module + 0x84u, __builtin_bit_cast(unsigned, state));
    Write(module + 0x88u, 0xffffffffu);
    ClearByte(module + 0x50u);
    const unsigned reply = AudioRuntimeSession::ServiceChannel(2);
    return WithLowByte(reply, reply != 0);
}

unsigned SpeechModule::QueueStream(const unsigned* position) {
    volatile unsigned actual = Address(position);
    return QueueIncoming(this, &actual);
}

unsigned SpeechModule::QueueIncoming(SpeechModule* self, volatile unsigned* actual) {
    const unsigned module = Address(self);
    if (Read(static_cast<int>(NFS_ADDR(::nfs::audio::AudioGates().speechModuleEnabled))) == 0) return 1;
    if (Read(module + 0x2cu) == 0) return 1;
    void* const allocation = AudioAlloc(kPool, 0x2c,
        reinterpret_cast<const char*>(NFS_AT(rdata_008B1D84, 4)), 0);
    const unsigned position = actual[0];
    Write(module + 0x7cu, Address(allocation));
    *reinterpret_cast<volatile unsigned short*>(module + 0x8cu) = 0xffffu;
    ClearByte(Address(allocation) + 0x19u);
    ClearByte(Read(module + 0x7cu) + 4u);
    const unsigned first = Read(position);
    const unsigned table = Read(module);
    using OffsetFn = unsigned NFS_THISCALL(SpeechModule*, unsigned);
    const auto offsetFunction = reinterpret_cast<OffsetFn*>(Read(table + 0x1cu));
    const unsigned base = offsetFunction(self, first);
    const unsigned offset = base + Read(position + 4u);
    Write(Read(module + 0x7cu) + 0x28u, offset);
    const unsigned queuedOffset = Read(Read(module + 0x7cu) + 0x28u);
    const int reply = QueueWithName(self, queuedOffset);
    Write(module + 0x88u, __builtin_bit_cast(unsigned, reply));
    return 1;
}

unsigned SpeechModule::ReleaseStreamRequest() {
    const unsigned module = Address(this);
    const unsigned stream = Read(module + 0x2cu);
    if (stream == 0) return 0;
    const int hold = __builtin_bit_cast(int, Read(module + 0x88u));
    using HoldFn = void NFS_THISCALL(void*, int, int);
    ::nfs::CodeAt<HoldFn>(0x004b2280u)(reinterpret_cast<void*>(stream + 4u), hold, 0);
    const unsigned pending = Read(module + 0x7cu);
    ClearByte(module + 0x50u);
    unsigned reply = pending;
    if (pending != 0) {
        reply = FreeReply(reinterpret_cast<void*>(pending));
        Write(module + 0x7cu, 0);
    }
    return WithLowByte(reply, 1);
}

unsigned NFS_THISCALL SpeechModule::ReleaseStreamEntry(SpeechModule* self, unsigned) {
    return self->ReleaseStreamRequest();
}

unsigned NFS_THISCALL SpeechModule::RequestStreamEntry(SpeechModule*, int, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 8\n\tcall %c[body]\n\t"
                 "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12"
        : : [body] "i"(&SpeechModule::RequestIncoming) : "memory");
}
unsigned NFS_THISCALL SpeechModule::QueueStreamEntry(SpeechModule*, const unsigned*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 8\n\tcall %c[body]\n\t"
                 "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&SpeechModule::QueueIncoming) : "memory");
}
} // namespace nfs::audio

NFS_BIND_CODE(0x006ffc50, nfs::audio::SpeechModule::RequestStreamEntry);
NFS_DIAGNOSTIC_CODE(0x006ffc50, nfs::audio::SpeechModule::RequestStreamEntry);
NFS_BIND_CODE(0x006ffd00, nfs::audio::SpeechModule::QueueStreamEntry);
NFS_DIAGNOSTIC_CODE(0x006ffd00, nfs::audio::SpeechModule::QueueStreamEntry);
NFS_BIND_CODE(0x006ffd80, nfs::audio::SpeechModule::ReleaseStreamEntry);
NFS_DIAGNOSTIC_CODE(0x006ffd80, nfs::audio::SpeechModule::ReleaseStreamEntry);
