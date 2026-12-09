#pragma once

#include "core/original.h"
#include "game/lua/state/value_stack.h"

namespace nfs::lua {
class ParserValueWorkspace {
public:
    // Numeric input returns unchanged; text is parsed into the supplied Value.
    // The native entry borrows its first argument cell as the F32 destination.
    static Value* __attribute__((naked, noipa)) ResolveNumber(Value*, Value*);
private:
    static Value* ResolveIncoming(volatile unsigned* arguments);
};

// A twelve-byte parser record assembled from one word and an ordered pair.
// The fields remain raw: no ownership or tag interpretation is established.
struct __attribute__((may_alias)) ParserInputRecord {
    volatile unsigned first;
    volatile unsigned pair[2];

    static ParserInputRecord* NFS_THISCALL __attribute__((naked, noipa)) Initialize(
        ParserInputRecord*, const unsigned*, const unsigned*);
private:
    static ParserInputRecord* InitializeIncoming(ParserInputRecord*, volatile unsigned*);
};
static_assert(sizeof(ParserInputRecord) == 12);
static_assert(offsetof(ParserInputRecord, pair) == 4);
} // namespace nfs::lua
