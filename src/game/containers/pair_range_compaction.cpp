#include "game/containers/pair_range.h"
#include "game/containers/pair_sequence.h"

namespace nfs::containers {
namespace {
using AliasWord = unsigned __attribute__((may_alias));
}  // namespace

void* PairRange::CopyExceptKey(const void* first, const void* last,
                                void* destination, const unsigned* wanted) {
    unsigned source = reinterpret_cast<unsigned>(first);
    const unsigned end = reinterpret_cast<unsigned>(last);
    unsigned output = reinterpret_cast<unsigned>(destination);
    const auto* key = reinterpret_cast<const volatile AliasWord*>(wanted);
    while (source != end) {
        const unsigned comparison = *key;
        const auto* input = reinterpret_cast<const PairWords*>(source);
        const unsigned firstWord = input->first;
        if (comparison != firstWord) {
            auto* target = reinterpret_cast<PairWords*>(output);
            target->first = firstWord;
            target->second = input->second;
            output += 8u;
        }
        source += 8u;
    }
    return reinterpret_cast<void*>(output);
}

void* PairSequence::EraseAt(PairSequenceState* storage, void* output,
                              void* position) {
    const PairEraseArguments arguments{reinterpret_cast<unsigned>(output),
                                       reinterpret_cast<unsigned>(position)};
    return EraseIncoming(storage, &arguments);
}

__attribute__((noipa))
void* PairSequence::EraseIncoming(PairSequenceState* storage,
                                    const volatile PairEraseArguments* incoming) {
    const unsigned end = storage->last;
    unsigned position = incoming->position;
    // Keep the original position through compaction even when its incoming
    // word is itself covered by the shifted range.
    asm volatile("" : "+r"(position) : : "memory");
    PairRange::CopyForwardUnchecked(reinterpret_cast<void*>(position + 8u),
                                    reinterpret_cast<void*>(end),
                                    reinterpret_cast<void*>(position));
    // Native bounds the shift with its held end, then decrements the fresh
    // storage word. The output pointer is also read only after that store.
    storage->last = storage->last - 8u;
    const unsigned output = incoming->output;
    *reinterpret_cast<volatile AliasWord*>(output) = position;
    return reinterpret_cast<void*>(output);
}
}  // namespace nfs::containers
