#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

// Reads the game's tagged table stream. Its format carries no byte length.
class PackedTableReader final {
public:
    // Raw policy is tested by low byte for pointer/userdata items, but passed
    // in full to nested tables. Keep the original caller cell alive.
    // Success also leaves the held initial stream in ECX for native recursion.
    static int __attribute__((naked, noipa)) Read(
        ValueStack* state, const unsigned char* stream, unsigned rawPolicy);
    // The native NaN facade returns SETNE AL over the provider's raw EAX.
    static unsigned __attribute__((noipa)) ClassifyNumberBits(unsigned bits);

private:
    struct Arguments;
    PackedTableReader(ValueStack*, Arguments*, const unsigned char*, int depth);
    static int __attribute__((noipa)) ReadIncoming(Arguments*, const unsigned char** savedBegin);
    bool ReadItems(unsigned tag);
    bool ReadNumber(unsigned tag);
    void ReadText(unsigned tag);
    bool ReadUserData();
    int ReadNested();
    bool ResolveUserData(unsigned hash);
    unsigned CommitPair();
    unsigned ReadInitialTag();
    unsigned HashStringKey();
    void PushWord(unsigned kind, unsigned payload);

    ValueStack* const state_;
    Arguments* const incoming_;
    const unsigned char* const begin_;
    const unsigned char* cursor_;
    const int depth_;
    volatile unsigned char keyDue_;
};

}  // namespace nfs::lua
