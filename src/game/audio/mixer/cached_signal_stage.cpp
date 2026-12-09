#include "game/audio/mixer/cached_signal_stage.h"

#include "game/audio/memory/audio_record_arena.h"
#include "core/hook.h"

namespace nfs::audio {
void* CopyBlock_819670(void* destination, const void* source, unsigned bytes);

namespace {
// The source gets the held frame count, but original input/output words remain
// live after allocation and the source callback. The target loads with PUSH5.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
int PullUpstream(CachedSignalState* state, volatile unsigned* incoming, int frames) {
    int answer;
    asm volatile("mov %[state],%%eax\n\tmov 8(%%eax),%%eax\n\t"
                 "mov %[incoming],%%edx\n\tpush $1\n\tpush 8(%%edx)\n\t"
                 "push 12(%%edx)\n\tpush %[frames]\n\tpush %%eax\n\t"
                 "call *(%%eax)\n\tadd $20,%%esp"
                 : "=a"(answer)
                 : [state] "m"(state), [incoming] "m"(incoming), [frames] "m"(frames)
                 : "ecx", "edx", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return answer;
}

// Copies can overwrite the node or original argument cells. Keep the first
// packet pending while the second copy reads fresh input and cache pointers.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void CaptureBlock(CachedSignalState* state, volatile unsigned* incoming, unsigned bytes) {
    asm volatile("mov %[state],%%esi\n\tmov %[incoming],%%ebx\n\tmov %[bytes],%%edi\n\t"
                 "push %%edi\n\tpush 8(%%ebx)\n\tpush 12(%%ebx)\n\tcall %P[copy]\n\t"
                 "push %%edi\n\tpush 8(%%ebx)\n\tpush 0x1c(%%esi)\n\tcall %P[copy]\n\t"
                 "add $24,%%esp\n\tmovw $0,0x26(%%esi)"
                 : : [state] "m"(state), [incoming] "m"(incoming), [bytes] "m"(bytes),
                     [copy] "i"(&CopyBlock_819670)
                 : "eax", "ebx", "ecx", "edx", "esi", "edi", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void ReplayBlock(CachedSignalState* state, volatile unsigned* incoming, unsigned bytes) {
    asm volatile("mov %[state],%%esi\n\tmov %[incoming],%%edx\n\t"
                 "push %[bytes]\n\tpush 0x1c(%%esi)\n\tpush 12(%%edx)\n\t"
                 "call %P[copy]\n\tadd $12,%%esp\n\tmovw $1,0x24(%%esi)"
                 : : [state] "m"(state), [incoming] "m"(incoming), [bytes] "m"(bytes),
                     [copy] "i"(&CopyBlock_819670)
                 : "eax", "ecx", "edx", "esi", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
} // namespace

int CachedSignalStage::Initialize(CachedSignalState* state) {
    auto& node = *static_cast<volatile CachedSignalState*>(state);
    node.source = nullptr;
    node.unk_0c = 0;
    node.unk_10 = 0;
    node.unk_14 = 0;
    node.active = 0;
    node.releaseEntry = reinterpret_cast<unsigned>(&Release);
    node.pullEntry = reinterpret_cast<unsigned>(&Pull);
    node.capacity = 0;
    node.samples = nullptr;
    node.replayed = 0;
    node.refreshNeeded = 1;
    return 0;
}

void* CachedSignalStage::Release(CachedSignalState* state) {
    void* const samples = static_cast<volatile CachedSignalState*>(state)->samples;
    if (samples == nullptr) return nullptr;
    // Native does not clear the pointer or capacity after releasing storage.
    return AudioRecordArena::ReleaseBlock(samples);
}

void CachedSignalStage::EnsureCapacity(CachedSignalState* state, int frames, unsigned bytes) {
    auto& node = *static_cast<volatile CachedSignalState*>(state);
    if (node.capacity >= frames) return;
    void* const samples = node.samples;
    if (samples != nullptr) AudioRecordArena::ReleaseBlock(samples);
    void* const made = AudioRecordArena::Allocate(bytes);
    node.samples = made;
    node.capacity = frames;
}

int CachedSignalStage::PullIncoming(volatile unsigned* incoming) {
    auto* const state = reinterpret_cast<CachedSignalState*>(incoming[0]);
    auto& node = *static_cast<volatile CachedSignalState*>(state);
    if (node.replayed != 0) {
        node.replayed = 0;
        node.refreshNeeded = 1;
    }
    const int frames = __builtin_bit_cast(int, incoming[1]);
    const unsigned bytes = static_cast<unsigned>(frames) << 2;
    EnsureCapacity(state, frames, bytes);
    if (node.refreshNeeded != 0) {
        const int answer = PullUpstream(state, incoming, frames);
        if (answer <= 0) return answer;
        CaptureBlock(state, incoming, bytes);
    } else {
        ReplayBlock(state, incoming, bytes);
    }
    return frames;
}

int __attribute__((naked)) CachedSignalStage::Pull(CachedSignalState*, int, void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&PullIncoming));
}
} // namespace nfs::audio

NFS_BIND_CODE(0x008246e8, nfs::audio::CachedSignalStage::Pull);
NFS_DIAGNOSTIC_CODE(0x008246e8, nfs::audio::CachedSignalStage::Pull);
NFS_BIND_CODE(0x00824786, nfs::audio::CachedSignalStage::Release);
NFS_DIAGNOSTIC_CODE(0x00824786, nfs::audio::CachedSignalStage::Release);
NFS_BIND_CODE(0x00824799, nfs::audio::CachedSignalStage::Initialize);
NFS_DIAGNOSTIC_CODE(0x00824799, nfs::audio::CachedSignalStage::Initialize);
