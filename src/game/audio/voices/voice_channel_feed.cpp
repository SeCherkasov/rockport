#include "game/audio/voices/voice_channel_feed.h"
#include "game/net/voice/voice_datagram_endpoint.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::time { unsigned TickCount(); }
namespace nfs::audio {
namespace {
template<class T> volatile T& Field(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
class ChannelView final {
public:
    explicit ChannelView(void* channel) : channel_(channel) {}
    bool IsCollecting() const { return Field<int>(channel_, 0x28) == 2; }
    unsigned char Pending() const { return Field<unsigned char>(channel_, 0x435); }
    unsigned LastSend() const { return Field<unsigned>(channel_, 0x440); }
    bool HasPeer() const { return Field<unsigned>(channel_, 0x458) != 0; }
    bool Append(const volatile unsigned* input);
    void Clear() {
        Field<unsigned char>(channel_, 0x435) = 0;
        Field<unsigned>(channel_, 0x2c) = 0;
    }
private:
    void* channel_;
};
bool ChannelView::Append(const volatile unsigned* input) {
    // The copy can alias the incoming packet or the channel's counters.
    const unsigned destination = reinterpret_cast<unsigned>(channel_) +
                                 Field<unsigned>(channel_, 0x2c) + 0x35u;
    const unsigned bytes = input[2];
    const void* const source = reinterpret_cast<const void*>(input[1]);
    CopyBlock(reinterpret_cast<void*>(destination), source, bytes);
    const unsigned fill = Field<unsigned>(channel_, 0x2c);
    const unsigned char blocks = static_cast<unsigned char>(Pending() + 1u);
    Field<unsigned>(channel_, 0x2c) = fill + bytes;
    Field<unsigned char>(channel_, 0x435) = blocks;
    return blocks == 1;
}
class EngineView final {
public:
    explicit EngineView(void* engine) : engine_(engine) {}
    int Count() const { return Field<int>(engine_, 0x10); }
    void* Channel(const volatile unsigned* offsetCell) const {
        const unsigned base = Field<unsigned>(engine_, 0x14);
        return reinterpret_cast<void*>(base + *offsetCell);
    }
    bool Selects(unsigned index) const {
        return (Field<unsigned>(engine_, 0x18) & (1u << (index & 31u))) != 0;
    }
private:
    void* engine_;
};
// The first two datagram words are pending before flag publication and the
// endpoint read. Stamps and the fresh engine flags are read while all four
// words remain pending, as in 864E43..864E63. Stable EBP owns all operands.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void SendCollected(void* channel, void* engine, unsigned flag, unsigned now) {
    asm volatile("mov %[channel],%%esi\n\tmov %[engine],%%edi\n\t"
                 "mov %[now],%%ebx\n\tmov 0x2c(%%esi),%%edx\n\t"
                 "add $6,%%edx\n\tpush %%edx\n\tlea 0x30(%%esi),%%eax\n\t"
                 "push %%eax\n\tmov %[flag],%%ecx\n\tmov %%cl,0x34(%%esi)\n\t"
                 "mov (%%edi),%%ecx\n\tpush %%esi\n\tpush %%ecx\n\t"
                 "call %P[send]\n\tmov %%ebx,0x43c(%%esi)\n\t"
                 "mov %%ebx,0x440(%%esi)\n\tmov 0x24(%%edi),%%eax\n\t"
                 "add $16,%%esp\n\tor $0x100,%%eax\n\tmov %%eax,0x24(%%edi)"
                 : : [channel] "m"(channel), [engine] "m"(engine),
                     [flag] "m"(flag), [now] "m"(now),
                     [send] "i"(&::nfs::net::VoiceDatagramEndpoint::Send)
                 : "eax", "ebx", "ecx", "edx", "esi", "edi", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
} // namespace
__attribute__((noipa))
int VoiceChannelFeed::FeedIncoming(const volatile unsigned* input) {
    void* const engine = reinterpret_cast<void*>(input[0]);
    EngineView view(engine);
    unsigned index = 0;
    if (view.Count() <= 0) return 0;
    // Native keeps engine in EBX and reuses its incoming word as mutable
    // offset scratch. The caller packet is writable, even through this view.
    volatile unsigned& offset = *const_cast<volatile unsigned*>(input);
    offset = 0;
    for (;;) {
        void* const channel = view.Channel(&offset);
        ChannelView target(channel);
        if (target.IsCollecting() && view.Selects(index) && target.Append(input)) {
            const unsigned now = ::nfs::time::TickCount();
            // The clock may mutate the original flag word.
            const unsigned flag = *reinterpret_cast<const volatile unsigned char*>(input + 3);
            Flush(now, flag, channel, engine);
        }
        // Data copies and either callback may have overwritten this cell.
        // Reload it before the fresh count; publish even on the final pass.
        const unsigned previousOffset = offset;
        const int count = view.Count();
        ++index;
        offset = previousOffset + 0x45cu;
        if (__builtin_bit_cast(int, index) >= count)
            return __builtin_bit_cast(int, index);
    }
}
__attribute__((noipa))
void VoiceChannelFeed::FlushIncoming(unsigned flag, void* channel, void* engine,
                                     const volatile unsigned* incomingTick) {
    ChannelView target(channel);
    const unsigned char pending = target.Pending();
    const unsigned now = *incomingTick;
    if (pending != 1) {
        if (pending == 0) return;
        const unsigned elapsed = now - target.LastSend();
        if (__builtin_bit_cast(int, elapsed) < 100) return;
    }
    if (target.HasPeer()) SendCollected(channel, engine, flag, now);
    target.Clear();
}
void VoiceChannelFeed::Flush(unsigned now, unsigned flag, void* channel, void* engine) {
    FlushIncoming(flag, channel, engine, &now);
}
__attribute__((naked))
int VoiceChannelFeed::Feed(void*, const void*, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[target]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : [target] "i"(&VoiceChannelFeed::FeedIncoming) : "memory");
}
__attribute__((naked))
void VoiceChannelFeed::FlushEntry(unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[target]\n\tadd $16,%%esp\n\t.cfi_adjust_cfa_offset -16\n\tret"
                 : : [target] "i"(&VoiceChannelFeed::FlushIncoming) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x00864f40, nfs::audio::VoiceChannelFeed::Feed);
NFS_DIAGNOSTIC_CODE(0x00864f40, nfs::audio::VoiceChannelFeed::Feed);
NFS_BIND_CODE(0x00864e10, nfs::audio::VoiceChannelFeed::FlushEntry);
NFS_DIAGNOSTIC_CODE(0x00864e10, nfs::audio::VoiceChannelFeed::FlushEntry);
