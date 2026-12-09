#include "game/memory/pools/pooled_list_nodes.h"
#include "game/audio/voices/sample_wrapper.h"
#include "game/audio/voices/stitch_playback_detail.h"
#include "game/memory/legacy/memory.h"

namespace nfs::stl { void* NFS_THISCALL RingNodeAt_45d380(void*, unsigned); }
namespace nfs::audio {
using namespace playbackdetail;
namespace {
//4C79AD..B6: capture size and table, then resolve target with pending2.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void ReleaseBank(PlaybackBank* bank, void* buffer) {
    asm volatile("mov %[bank],%%ecx\n\tmov 8(%%ecx),%%eax\n\tmov (%%ecx),%%edx\n\t"
                 "push %%eax\n\tpush %[buffer]\n\tcall *8(%%edx)"
      : : [bank] "m"(bank), [buffer] "m"(buffer)
      : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

// The free argument is published between the two unlink stores. Native reads
// the list's new first link while that argument is still on the stack.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned UnlinkFirst(containers::RingLinks* head) {
    unsigned next;
    asm volatile("mov (%%esi),%%eax\n\tmov (%%eax),%%ecx\n\tmov 4(%%eax),%%edx\n\t"
                 "mov %%ecx,(%%edx)\n\tpush %%eax\n\tmov %%edx,4(%%ecx)\n\t"
                 "call %P[release]\n\tmov (%%esi),%%eax\n\tadd $4,%%esp"
      : "=a"(next), "+S"(head)
      : [release] "i"(&memory::PooledListNodes::Release)
      : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return next;
}

// Publish request+4 first, then decrement the fresh queue count, then Play.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned PlayLast(PlaybackBank* bank, unsigned heldCount) {
    unsigned remaining;
    asm volatile("mov 4(%%esi),%%edx\n\tmov %[count],%%eax\n\t"
                 "mov -8(%%edx,%%eax,8),%%ecx\n\tmov -4(%%edx,%%eax,8),%%eax\n\t"
                 "mov 12(%%esi),%%edx\n\tadd $4,%%eax\n\tdec %%edx\n\tpush %%eax\n\t"
                 "mov %%edx,12(%%esi)\n\tcall %P[play]\n\tmov 12(%%esi),%%eax"
      : "=a"(remaining), "+S"(bank)
      : [count] "m"(heldCount), [play] "i"(&PlaySample_4c7a00)
      : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return remaining;
}
}

unsigned StitchPlayback::Get(unsigned bank, unsigned position) {
    // No bounds guard: native caller owns the bank index contract.
    auto* head = reinterpret_cast<unsigned char*>(this) + bank * 8u + 4u;
    void* node = stl::RingNodeAt_45d380(head, position);
    return Word(node, 8);
}

void StitchPlayback::DestroyAll() {
    for (unsigned i = 0; i != kPlaybackBankCount; ++i) {
        PlaybackBank* bank = Bank(i);
        if (bank->count > 0) bank->count = 0;
        void* const buffer = bank->entries;
        if (buffer != nullptr) {
            ReleaseBank(bank, buffer);
            bank->entries = nullptr; bank->bytes = 0; bank->count = 0;
        }
        auto* head = &stitches[i];
        unsigned node = Word(head);
        while (node != reinterpret_cast<unsigned>(head)) node = UnlinkFirst(head);
    }
}

void StitchPlayback::Update() {
    for (unsigned i = 0; i != kPlaybackBankCount; ++i) {
        PlaybackBank* bank = Bank(i);
        unsigned count = static_cast<unsigned>(bank->count);
        while (count != 0) count = PlayLast(bank, count);
    }
}
}
