#include "game/audio/formats/signed_byte_pcm.h"
#include "game/audio/voices/voice_description_table.h"
#include "game/audio/streams/stream_callback_registry.h"
#include "game/audio/streams/buffered_channel_stream_handler.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
void ZeroFill_822050(void* output, int bytes);
}
namespace nfs::video { int FindSlotByIdentifier_826838(int identifier); }

namespace nfs::audio {
namespace {
template<class T> volatile T& At(unsigned address) { return *reinterpret_cast<volatile T*>(address); }
unsigned Word(int value) { return __builtin_bit_cast(unsigned, value); }
int Signed(unsigned value) { return __builtin_bit_cast(int, value); }
int* ResultCell(volatile unsigned* cell) { return reinterpret_cast<int*>(const_cast<unsigned*>(cell)); }
using WidenSamples = void(int, const void*, float*);
}

__attribute__((noipa)) int BufferedChannelStreamHandler::SetupIncoming(volatile unsigned* input) {
    auto& node = *reinterpret_cast<volatile BufferedChannelStreamState*>(input[0]);
    const unsigned source = input[1];
    node.pullEntry = reinterpret_cast<unsigned>(&Pull);
    const int index = At<int>(source + 0x1cu);
    const int link = VoiceDescriptionTable::LinkedOrSelf(index);
    const int channel = video::FindSlotByIdentifier_826838(link);
    node.channel = channel;
    const int freshIndex = At<int>(source + 0x1cu);
    const int place = VoiceDescriptionTable::PositionInParent(freshIndex);
    node.length = 0xffffffffu;
    node.entry = static_cast<unsigned char>(place);
    node.buffer = 0;
    node.position = 0;
    const unsigned char wide = At<unsigned char>(source + 0x18u);
    node.wide = wide;
    node.owed = 0;
    return 0;
}

bool BufferedChannelStreamHandler::AcquireBuffer(BufferedChannelStreamState* state,
                                                volatile unsigned* input) {
    auto& node = *static_cast<volatile BufferedChannelStreamState*>(state);
    const int entry = node.entry;
    const int channel = node.channel;
    // Native Take writes length into the original output formal and flag into
    // the original state formal; held state/output remain separate values.
    const int answer = ::nfs::audio::StreamCallbackRegistry::Take(channel, entry, ResultCell(input + 3), ResultCell(input));
    node.buffer = Word(answer);
    if (answer == 0) return false;
    const unsigned length = input[3];
    node.position = 0;
    node.length = length;
    return true;
}

void BufferedChannelStreamHandler::Widen(BufferedChannelStreamState* state,
                                        unsigned position, int count, unsigned output) {
    auto& node = *static_cast<volatile BufferedChannelStreamState*>(state);
    const bool wide = node.wide != 0;
    const unsigned buffer = node.buffer;
    if (wide) {
        auto* const convert = At<WidenSamples*>(NFS_AT(bss_009C2528));
        convert(count, reinterpret_cast<const void*>(buffer + position * 2u), reinterpret_cast<float*>(output));
    } else {
        SignedBytePcm::Expand(count,
            reinterpret_cast<const unsigned char*>(buffer + position),
            reinterpret_cast<unsigned*>(output));
    }
}

__attribute__((noipa)) int BufferedChannelStreamHandler::PullIncoming(volatile unsigned* input) {
    unsigned output = input[3];
    auto* const state = reinterpret_cast<BufferedChannelStreamState*>(input[0]);
    auto& node = *static_cast<volatile BufferedChannelStreamState*>(state);
    const unsigned owed = node.owed;
    if (owed != 0) {
        const int entry = node.entry;
        const int channel = node.channel;
        ::nfs::audio::StreamCallbackRegistry::Refund(channel, entry, Signed(owed));
        node.owed = 0;
    }
    while (Signed(input[1]) > 0) {
        const unsigned position = node.position;
        const unsigned length = node.length;
        if (Signed(position) >= Signed(length) && !AcquireBuffer(state, input)) {
            if (node.owed != 0) {
                const unsigned remaining = input[1];
                ZeroFill_822050(reinterpret_cast<void*>(output), Signed(remaining << 2));
            }
            return Signed(node.owed);
        }
        const unsigned freshPosition = node.position;
        const unsigned freshLength = node.length;
        unsigned count = freshLength - freshPosition;
        const unsigned wanted = input[1];
        if (Signed(wanted) < Signed(count)) count = wanted;
        Widen(state, freshPosition, Signed(count), output);
        node.position = node.position + count;
        input[1] = input[1] - count;
        node.owed = node.owed + count;
        output += count << 2;
    }
    return Signed(node.owed);
}

__attribute__((naked, noipa)) int BufferedChannelStreamHandler::Setup(BufferedChannelStreamState*, unsigned char*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret" : : "i"(&SetupIncoming));
}
__attribute__((naked, noipa)) int BufferedChannelStreamHandler::Pull(BufferedChannelStreamState*, int, unsigned, float*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret" : : "i"(&PullIncoming));
}
} // namespace nfs::audio
NFS_BIND_CODE(0x00827182, nfs::audio::BufferedChannelStreamHandler::Pull);
NFS_DIAGNOSTIC_CODE(0x00827182, nfs::audio::BufferedChannelStreamHandler::Pull);
NFS_BIND_CODE(0x00827245, nfs::audio::BufferedChannelStreamHandler::Setup);
NFS_DIAGNOSTIC_CODE(0x00827245, nfs::audio::BufferedChannelStreamHandler::Setup);
