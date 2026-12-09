#include "game/audio/speech/speech_controller.h"

#include "core/hook.h"
#include "game/audio/voices/stitch_wrapper.h"

namespace nfs::audio {
namespace {
using Word = unsigned __attribute__((may_alias));
unsigned Address(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
unsigned Read(unsigned address) { return *reinterpret_cast<const volatile Word*>(address); }
void Write(unsigned address, unsigned value) {
    *reinterpret_cast<volatile Word*>(address) = value;
}
using Pick = int NFS_THISCALL(void*, int, int);
using Block = void* NFS_THISCALL(void*, unsigned*);

// Capture the physical reply of a TC1 provider without changing its prototype.
// The actual provider argument cell is created here, as by the native PUSH.
__attribute__((naked, noipa))
unsigned ThiscallReply(unsigned, void*, unsigned) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "pushl %%ebx\n\t.cfi_offset 3,-12\n\t"
        "movl 8(%%ebp),%%ebx\n\tmovl 12(%%ebp),%%ecx\n\t"
        "andl $-16,%%esp\n\tsubl $12,%%esp\n\tpushl 16(%%ebp)\n\t"
        "call *%%ebx\n\t"
        "leal -4(%%ebp),%%esp\n\tpopl %%ebx\n\t.cfi_restore 3\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_restore 5\n\t"
        ".cfi_def_cfa 4,4\n\tret" ::: "memory");
}
} // namespace

unsigned SpeechController::Prestep() {
    // The only direct client discards this reply. Native entry retains EAX.
    return PrestepIncoming(this, 0u);
}

unsigned SpeechController::PrestepIncoming(SpeechController* self, unsigned incomingReply) {
    const unsigned owner = Address(self);
    const unsigned wrapper = Read(owner + 0x98u);
    if (wrapper == 0) return incomingReply;

    const unsigned char pending =
        *reinterpret_cast<const volatile unsigned char*>(wrapper + 0x20u);
    if (pending == 0) {
        const unsigned deleter = Read(Read(wrapper));
        const unsigned reply = ThiscallReply(deleter, reinterpret_cast<void*>(wrapper), 1u);
        Write(owner + 0x98u, 0);
        return reply;
    }

    const unsigned level = static_cast<unsigned>(CodeAt<Pick>(0x004eb7d0u)(
        reinterpret_cast<void*>(Read(owner + 0x44u)), 0x0d, 0));
    // Native reloads the wrapper before publishing the returned level at A0.
    void* const current = reinterpret_cast<void*>(Read(owner + 0x98u));
    Write(owner + 0xa0u, level);
    return ThiscallReply(reinterpret_cast<unsigned>(&cStichWrapper_Update),
                         current, owner + 0x9cu);
}

unsigned NFS_THISCALL SpeechController::PrestepEntry(SpeechController*) {
    asm volatile(
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\taddl $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret"
        : : [body] "i"(&SpeechController::PrestepIncoming) : "memory");
}

int SpeechController::BankLevel(int kind) {
    const unsigned owner = Address(this);
    const unsigned picker = Read(owner + 0x44u);
    unsigned level = 0;
    if (picker != 0) {
        const unsigned index = static_cast<unsigned>(kind) - 1u;
        if (index < 8u) {
            constexpr int banks[8] = {0x0b, 0x0a, 3, 4, 5, 6, 7, 8};
            level = static_cast<unsigned>(CodeAt<Pick>(0x004eb7d0u)(
                reinterpret_cast<void*>(picker), banks[index], 0));
        } else {
            level = static_cast<unsigned>(CodeAt<Pick>(0x004eb7d0u)(
                reinterpret_cast<void*>(picker), 0x0e, 0));
            const unsigned event = Read(owner + 0x88u);
            if (event != 0 && Read(event + 8u) == 0xccu &&
                CodeAt<Block>(0x004b1d60u)(reinterpret_cast<void*>(event), nullptr) != nullptr) {
                const unsigned block = Address(CodeAt<Block>(0x004b1d60u)(
                    reinterpret_cast<void*>(Read(owner + 0x88u)), nullptr));
                if (block != 0 && Read(block) == 2u && Read(block + 4u) == 0x40u) {
                    // Native LEA wraps in 32 bits before the signed tests.
                    const int doubled = __builtin_bit_cast(int, level + level);
                    level = doubled <= 0 ? 0u :
                        doubled <= 0x7fff ? static_cast<unsigned>(doubled) : 0x7fffu;
                }
            }
        }
    }
    const unsigned flags = Read(owner + 0x28u);
    if ((flags & 0x200u) != 0 && (flags & 0x20u) == 0) return 0;
    return __builtin_bit_cast(int, level);
}

int NFS_THISCALL SpeechController::BankLevelEntry(SpeechController* self, int kind) {
    return self->BankLevel(kind);
}
} // namespace nfs::audio

NFS_BIND_CODE(0x006ff9e0, nfs::audio::SpeechController::PrestepEntry);
NFS_DIAGNOSTIC_CODE(0x006ff9e0, nfs::audio::SpeechController::PrestepEntry);
NFS_BIND_CODE(0x006ffa30, nfs::audio::SpeechController::BankLevelEntry);
NFS_DIAGNOSTIC_CODE(0x006ffa30, nfs::audio::SpeechController::BankLevelEntry);
