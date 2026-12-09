#if defined(__i386__)
#include "game/audio/codec/word_block_decoder.h"
#include "game/audio/streams/word_run_stream_handler.h"
#include "core/hook.h"

namespace nfs::audio {
template<unsigned Door> void* CodecAlloc(unsigned size);
template<unsigned Door> void* CodecFree(void* block);
void ZeroFill_822050(void* destination, int bytes);
namespace {
using RawWord = unsigned __attribute__((may_alias));
volatile RawWord& WordAt(unsigned address) { return *reinterpret_cast<volatile RawWord*>(address); }
unsigned Word(int value) { return __builtin_bit_cast(unsigned, value); }
int Signed(unsigned value) { return __builtin_bit_cast(int, value); }
unsigned** Cursor(volatile unsigned* cell) {
    return reinterpret_cast<unsigned**>(const_cast<unsigned*>(cell));
}
}

__attribute__((noipa)) unsigned WordRunStreamHandler::SetupIncoming(volatile unsigned* incoming) {
    auto& node = *reinterpret_cast<volatile WordRunStreamState*>(incoming[0]);
    // Both pointers are held before publishing the two handlers.
    const unsigned description = incoming[1];
    node.pullEntry = reinterpret_cast<unsigned>(&Pull);
    node.releaseEntry = reinterpret_cast<unsigned>(&Release);
    const unsigned data = WordAt(description);
    node.data = data;
    const unsigned limit = WordAt(description + 0x0cu);
    node.position = 0;
    node.limit = limit;
    void* const allocation = CodecAlloc<0x00828af7u>(0xa8u);
    void* const decoder = allocation == nullptr ? nullptr : WordBlockDecoder::Reset(allocation);
    node.decoder = decoder;
    WordAt(description + 0x28u) = reinterpret_cast<unsigned>(&Position);
    const unsigned samples = node.limit;
    void* const target = node.decoder;
    const unsigned encodedData = node.data;
    return Word(WordBlockDecoder::Attach(target, reinterpret_cast<void*>(encodedData), samples << 2, samples));
}

__attribute__((noipa)) int WordRunStreamHandler::PullIncoming(volatile unsigned* incoming) {
    const unsigned output = incoming[3];
    auto& node = *reinterpret_cast<volatile WordRunStreamState*>(incoming[0]);
    incoming[3] = output;
    const unsigned position = node.position;
    const unsigned limit = node.limit;
    if (Signed(position) >= Signed(limit)) return -1;
    void* const decoder = node.decoder;
    const int wanted = Signed(incoming[1]);
    const int taken = WordBlockDecoder::Pull(decoder, Cursor(incoming + 3), wanted);
    // Native reloads the actual output cell before updating the state count.
    const unsigned cursor = incoming[3];
    node.position = node.position + Word(taken);
    const unsigned tail = cursor + (Word(taken) << 2);
    incoming[3] = tail;
    if (taken >= wanted) return taken;
    const unsigned missing = Word(wanted) - Word(taken);
    ZeroFill_822050(reinterpret_cast<void*>(tail), Signed(missing << 2));
    return Signed(Word(taken) + missing);
}

unsigned WordRunStreamHandler::Position(WordRunStreamState* state) {
    return static_cast<volatile WordRunStreamState*>(state)->position;
}
void* WordRunStreamHandler::Release(WordRunStreamState* state) {
    void* const decoder = static_cast<volatile WordRunStreamState*>(state)->decoder;
    return decoder == nullptr ? nullptr : CodecFree<0x00828afdu>(decoder);
}

__attribute__((naked, noipa)) unsigned WordRunStreamHandler::Setup(WordRunStreamState*, unsigned char*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : "i"(&SetupIncoming));
}
__attribute__((naked, noipa)) int WordRunStreamHandler::Pull(WordRunStreamState*, int, unsigned, unsigned*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : "i"(&PullIncoming));
}
} // namespace nfs::audio
NFS_BIND_CODE(0x008270b0, nfs::audio::WordRunStreamHandler::Pull);
NFS_DIAGNOSTIC_CODE(0x008270b0, nfs::audio::WordRunStreamHandler::Pull);
NFS_BIND_CODE(0x00827107, nfs::audio::WordRunStreamHandler::Position);
NFS_DIAGNOSTIC_CODE(0x00827107, nfs::audio::WordRunStreamHandler::Position);
NFS_BIND_CODE(0x0082710f, nfs::audio::WordRunStreamHandler::Release);
NFS_DIAGNOSTIC_CODE(0x0082710f, nfs::audio::WordRunStreamHandler::Release);
NFS_BIND_CODE(0x00827122, nfs::audio::WordRunStreamHandler::Setup);
NFS_DIAGNOSTIC_CODE(0x00827122, nfs::audio::WordRunStreamHandler::Setup);

#endif
