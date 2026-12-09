#include "game/containers/pair_sequence.h"

namespace nfs::containers {
namespace {
unsigned PairIndex(unsigned first, unsigned position) {
    return static_cast<unsigned>(static_cast<int>(position - first) >> 3);
}

unsigned InsertionIndex(const PairSequenceState* storage, unsigned position) {
    const unsigned first = storage->first;
    if (first == 0u) return 0u;
    const unsigned occupied = PairIndex(first, storage->last);
    return occupied != 0u ? PairIndex(first, position) : 0u;
}

template <bool Pooled>
unsigned* InsertSingle(PairSequenceState* storage,
                       const volatile PairSingleInsertArguments* incoming) {
    // Native reads position before first/last, but value only after calculating
    // the index. The child's three words are copies, not these parent homes.
    unsigned position = incoming->position;
    asm volatile("" : "+r"(position) : : "memory");
    const unsigned index = InsertionIndex(storage, position);
    const unsigned value = incoming->value;
    if constexpr (Pooled) {
        PairSequence::InsertPooled(storage, reinterpret_cast<void*>(position), 1u,
                                   reinterpret_cast<const void*>(value));
    } else {
        PairSequence::Insert(storage, reinterpret_cast<void*>(position), 1u,
                             reinterpret_cast<const void*>(value));
    }
    // Reallocation and aliased incoming homes can change both of these words.
    // Native reloads first before reading the actual output home.
    const unsigned first = storage->first;
    const unsigned output = incoming->output;
    *reinterpret_cast<volatile unsigned*>(output) = first + index * 8u;
    return reinterpret_cast<unsigned*>(output);
}
}  // namespace

unsigned* PairSequence::InsertOne(PairSequenceState* storage, unsigned* output,
                                   void* position, const void* value) {
    PairSingleInsertArguments incoming{reinterpret_cast<unsigned>(output),
        reinterpret_cast<unsigned>(position), reinterpret_cast<unsigned>(value)};
    return InsertOneIncoming(storage, &incoming);
}

unsigned* PairSequence::InsertOnePooled(PairSequenceState* storage, unsigned* output,
                                         void* position, const void* value) {
    PairSingleInsertArguments incoming{reinterpret_cast<unsigned>(output),
        reinterpret_cast<unsigned>(position), reinterpret_cast<unsigned>(value)};
    return InsertOnePooledIncoming(storage, &incoming);
}

__attribute__((noipa))
unsigned* PairSequence::InsertOneIncoming(
    PairSequenceState* storage, const volatile PairSingleInsertArguments* incoming) {
    return InsertSingle<false>(storage, incoming);
}

__attribute__((noipa))
unsigned* PairSequence::InsertOnePooledIncoming(
    PairSequenceState* storage, const volatile PairSingleInsertArguments* incoming) {
    return InsertSingle<true>(storage, incoming);
}
}  // namespace nfs::containers
