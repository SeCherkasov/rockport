#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

// Measures or writes one tagged table, including its closing zero byte.
// A null output measures; policy retains its full incoming word for recursion.
class PackedTableWriter {
public:
    static int __attribute__((naked, noipa)) Write(
        ValueStack* state, unsigned char* output, unsigned policy);

private:
    struct Arguments;
    struct NumberScratch;
    struct TextScratch;

    PackedTableWriter(ValueStack*, Arguments*, unsigned char*, bool packKeys);
    static int WriteIncoming(Arguments*);
    int WriteTable();
    void WritePair();
    volatile unsigned char* BeginItem(int index, unsigned& kind);
    void WriteBoolean(int index, volatile unsigned char* tag);
    void WriteNumber(int index, volatile unsigned char* tag);
    void WriteText(int index, volatile unsigned char* tag);
    void WriteLightUserData(int index);
    void WriteUserData(int index);
    void WriteNested();
    unsigned MetadataHash(int index);

    static unsigned InspectNumber(ValueStack*, int, volatile unsigned char*, NumberScratch*);
    static void InspectText(ValueStack*, int, volatile unsigned char*, TextScratch*);
    static void* ReadLightUserData(ValueStack*, int, const volatile unsigned*, unsigned* offset);
    static void CopyUserData(ValueStack*, int, unsigned size, Arguments*, unsigned offset);
    static Value* PushMetadata(ValueStack*, int, unsigned* hash);
    static Value* ResolveMetadata(ValueStack*, Value*);

    ValueStack* const state_;
    Arguments* const incoming_;
    unsigned char* output_;
    const bool packKeys_;
    volatile unsigned count_;
    volatile unsigned char tag_;
};

}  // namespace nfs::lua
