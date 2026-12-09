#include "game/video/streams/video_chunk_channel.h"
#include "core/hook.h"

namespace nfs::video {
unsigned ReadBigEndian_7f774f(const unsigned char* source, unsigned count);
namespace {
using Word = unsigned __attribute__((may_alias));
volatile Word& Cell(unsigned address) {
    return *reinterpret_cast<volatile Word*>(address);
}
unsigned long long WithHeld(unsigned result, unsigned held) {
    return static_cast<unsigned long long>(held) << 32 | result;
}
} // namespace

// 7FA41E: the borrowed chunk arrives in EAX. A missing chunk is a MAD key
// chunk for the caller's comparison; a present chunk supplies its header at +4.
__attribute__((noipa, force_align_arg_pointer))
unsigned NFS_REGPARM3 VideoChunkChannel::ReadMadTag(void* chunk) {
    if (chunk == nullptr) return 0x4d41446bu;
    const unsigned header = Cell(reinterpret_cast<unsigned>(chunk) + 4u);
    return ReadBigEndian_7f774f(reinterpret_cast<const unsigned char*>(header), 4u);
}

// Consuming a held chunk clears its ownership before any reader can run.
// The high word transports the stream without an aliasable extra home.
__attribute__((noipa, force_align_arg_pointer))
unsigned long long VideoChunkChannel::TakeHeld(unsigned stream) {
    const unsigned held = Cell(stream + 4u);
    if (held != 0) Cell(stream + 4u) = Cell(stream + 4u) & 0u;
    return WithHeld(held, stream);
}

// The callback may change the caller's output argument and the saved ESI.
// Reload the actual output only after Next, publish the chunk, then count it
// against the codec. Even a null chunk advances this counter.
__attribute__((noipa, force_align_arg_pointer))
unsigned long long VideoChunkChannel::PublishFetched(volatile unsigned* frame,
    unsigned codec, unsigned chunk, unsigned counterOffset) {
    const unsigned output = frame[2];
    Cell(output) = chunk;
    const unsigned counter = Cell(codec + counterOffset);
    Cell(codec + counterOffset) = counter + 1u;
    const unsigned savedEsi = frame[-1];
    return WithHeld(chunk, savedEsi);
}

// EBP-4 is seeded with incoming ECX, rather than zeroed or left uninitialized.
// Only the reader owns that native output home while its three-word cdecl
// packet is active; the TakeHeld helper has already returned at that point.
__attribute__((naked, noipa))
void* NFS_THISCALL VideoChunkChannel::Next(void*) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tpush %%ecx\n\tpush %%ecx\n\t"
        "call %P[take]\n\tadd $4,%%esp\n\tmov %%edx,%%ecx\n\ttest %%eax,%%eax\n\tjz 1f\n\t"
        ".cfi_remember_state\n\tleave\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret\n\t"
        "1:\n\t.cfi_restore_state\n\tlea -4(%%ebp),%%eax\n\tpush %%eax\n\t"
        "push 8(%%ecx)\n\tpush %%ecx\n\tcall *12(%%ecx)\n\tmov -4(%%ebp),%%eax\n\t"
        "add $12,%%esp\n\tleave\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        :: [take] "i"(&TakeHeld) : "memory");
}

// Preserve the original borrowed argument and callback-produced full EAX.
__attribute__((naked, noipa))
unsigned NFS_THISCALL VideoChunkChannel::GiveBack(void*, void*) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tpush 8(%%ebp)\n\tpush 8(%%ecx)\n\t"
        "push %%ecx\n\tcall *16(%%ecx)\n\tadd $12,%%esp\n\tpop %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret $4" ::: "memory");
}

// Codec-specific stream/count fields share one publication transaction.
// Raw fronts keep the original EBP/ESI homes and Next's callback stack.
#define CHUNK_FETCH_ENTRY(Method, StreamOffset, CounterOffset) \
__attribute__((naked, noipa)) \
void* NFS_THISCALL VideoChunkChannel::Method(void*, void**) { \
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t" \
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tpush %%esi\n\t.cfi_offset 6,-12\n\t" \
        "mov %%ecx,%%esi\n\tmov %c[stream](%%esi),%%ecx\n\tcall %P[next]\n\t" \
        "push %[counter]\n\tpush %%eax\n\tpush %%esi\n\tpush %%ebp\n\tcall %P[publish]\n\t" \
        "mov %%edx,%%esi\n\t.cfi_restore 6\n\tleave\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret $4" \
        :: [stream] "i"(StreamOffset), [counter] "i"(CounterOffset), \
           [next] "i"(&Next), [publish] "i"(&PublishFetched) : "memory"); \
}
CHUNK_FETCH_ENTRY(FetchVp6, 0x34, 0x20)
CHUNK_FETCH_ENTRY(FetchMad, 0x30, 0x1c)
#undef CHUNK_FETCH_ENTRY

// A null return does not call the stream and leaves incoming EAX intact.
// A nonnull return is a tail transfer after restoring the original EBP;
// GiveBack therefore receives the original caller's one-word argument packet.
#define CHUNK_RETURN_ENTRY(Method, StreamOffset) \
__attribute__((naked, noipa)) \
unsigned NFS_THISCALL VideoChunkChannel::Method(void*, void*) { \
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t" \
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tcmpl $0,8(%%ebp)\n\tjz 1f\n\t" \
        "mov %c[stream](%%ecx),%%ecx\n\t.cfi_remember_state\n\tpop %%ebp\n\t" \
        ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tjmp %P[give]\n\t1:\n\t.cfi_restore_state\n\t" \
        "pop %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret $4" \
        :: [stream] "i"(StreamOffset), [give] "i"(&GiveBack) : "memory"); \
}
CHUNK_RETURN_ENTRY(ReturnVp6, 0x34)
CHUNK_RETURN_ENTRY(ReturnMad, 0x30)
#undef CHUNK_RETURN_ENTRY
} // namespace nfs::video

NFS_BIND_CODE(0x007f9b15, nfs::video::VideoChunkChannel::Next);
NFS_BIND_CODE(0x007fa41e, nfs::video::VideoChunkChannel::ReadMadTag);
NFS_DIAGNOSTIC_CODE(0x007fa41e, nfs::video::VideoChunkChannel::ReadMadTag);
NFS_DIAGNOSTIC_CODE(0x007f9b15, nfs::video::VideoChunkChannel::Next);
NFS_BIND_CODE(0x007f9b39, nfs::video::VideoChunkChannel::GiveBack);
NFS_DIAGNOSTIC_CODE(0x007f9b39, nfs::video::VideoChunkChannel::GiveBack);
NFS_BIND_CODE(0x007f9d86, nfs::video::VideoChunkChannel::FetchVp6);
NFS_DIAGNOSTIC_CODE(0x007f9d86, nfs::video::VideoChunkChannel::FetchVp6);
NFS_BIND_CODE(0x007f9da1, nfs::video::VideoChunkChannel::ReturnVp6);
NFS_DIAGNOSTIC_CODE(0x007f9da1, nfs::video::VideoChunkChannel::ReturnVp6);
NFS_BIND_CODE(0x007fa455, nfs::video::VideoChunkChannel::FetchMad);
NFS_DIAGNOSTIC_CODE(0x007fa455, nfs::video::VideoChunkChannel::FetchMad);
NFS_BIND_CODE(0x007fa470, nfs::video::VideoChunkChannel::ReturnMad);
NFS_DIAGNOSTIC_CODE(0x007fa470, nfs::video::VideoChunkChannel::ReturnMad);
