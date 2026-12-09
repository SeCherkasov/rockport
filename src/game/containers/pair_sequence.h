#pragma once
#include <cstddef>
#include "core/original.h"

namespace nfs::containers {
// Pair insertion proves the three storage pointers; the leading word stays opaque.
struct __attribute__((may_alias)) PairSequenceState {
    unsigned unk_00;
    volatile unsigned first;
    volatile unsigned last;
    volatile unsigned end;
};
static_assert(offsetof(PairSequenceState, last) == 8);
static_assert(offsetof(PairSequenceState, first) == 4);
static_assert(offsetof(PairSequenceState, end) == 12);
static_assert(sizeof(PairSequenceState) == 16);

struct __attribute__((may_alias)) PairEraseArguments {
    volatile unsigned output;
    volatile unsigned position;
};
static_assert(offsetof(PairEraseArguments, position) == 4);
static_assert(sizeof(PairEraseArguments) == 8);

// These are the original caller words. Native reuses them for byte count,
// allocated buffer and reserved capacity while insertion is in progress.
struct __attribute__((may_alias)) PairInsertArguments {
    volatile unsigned where;
    volatile unsigned count;
    volatile unsigned value;
};
static_assert(sizeof(PairInsertArguments) == 12);

// A single-insertion front keeps the actual caller homes available after the
// range insertion callback. Only position is captured before inspecting storage.
struct __attribute__((may_alias)) PairSingleInsertArguments {
    volatile unsigned output;
    volatile unsigned position;
    volatile unsigned value;
};
static_assert(offsetof(PairSingleInsertArguments, position) == 4);
static_assert(offsetof(PairSingleInsertArguments, value) == 8);
static_assert(sizeof(PairSingleInsertArguments) == 12);

class PairSequence {
public:
    static unsigned* InsertOne(PairSequenceState* storage, unsigned* output,
                               void* position, const void* value);
    static unsigned* InsertOnePooled(PairSequenceState* storage, unsigned* output,
                                     void* position, const void* value);
    static unsigned* InsertOneIncoming(
        PairSequenceState* storage, const volatile PairSingleInsertArguments* incoming);
    static unsigned* InsertOnePooledIncoming(
        PairSequenceState* storage, const volatile PairSingleInsertArguments* incoming);
    static unsigned* NFS_THISCALL InsertOneBoundary(
        PairSequenceState* storage, unsigned* output, void* position, const void* value);
    static unsigned* NFS_THISCALL InsertOnePooledBoundary(
        PairSequenceState* storage, unsigned* output, void* position, const void* value);
    static unsigned InsertPooled(PairSequenceState* storage, void* where,
                                 unsigned count, const void* value);
    static unsigned InsertPooledIncoming(PairSequenceState* storage,
                                         volatile PairInsertArguments* incoming);
    static unsigned NFS_THISCALL InsertPooledBoundary(
        PairSequenceState* storage, void* where, unsigned count, const void* value);
    static unsigned Insert(PairSequenceState* storage, void* where, unsigned count,
                           const void* value);
    static unsigned InsertIncoming(PairSequenceState* storage,
                                   volatile PairInsertArguments* incoming);
    static void* EraseAt(PairSequenceState* storage, void* output, void* position);
    static void* EraseIncoming(PairSequenceState* storage,
                               const volatile PairEraseArguments* incoming);
};
}  // namespace nfs::containers
