#pragma once

#include "game/lua/memory/thread_storage.h"

namespace nfs::lua {

struct __attribute__((may_alias)) DebugInformationRecord {
    unsigned char unk_00[4];
    const char* volatile name;
    const char* volatile nameKind;
    const char* volatile functionKind;
    const char* volatile source;
    int volatile currentLine;
    unsigned volatile upvalueCount;
    int volatile lineDefined;
    char shortSource[0x3c];
    int volatile frameIndex;
};
static_assert(offsetof(DebugInformationRecord, name) == 0x04);
static_assert(offsetof(DebugInformationRecord, nameKind) == 0x08);
static_assert(offsetof(DebugInformationRecord, functionKind) == 0x0c);
static_assert(offsetof(DebugInformationRecord, source) == 0x10);
static_assert(offsetof(DebugInformationRecord, currentLine) == 0x14);
static_assert(offsetof(DebugInformationRecord, upvalueCount) == 0x18);
static_assert(offsetof(DebugInformationRecord, lineDefined) == 0x1c);
static_assert(offsetof(DebugInformationRecord, shortSource) == 0x20);
static_assert(offsetof(DebugInformationRecord, frameIndex) == 0x5c);
static_assert(sizeof(DebugInformationRecord) == 0x60);

// The native option walker advances the caller's actual second word.
struct __attribute__((may_alias)) DebugInformationOptions {
    ValueStack* volatile state;
    const char* volatile next;
};
static_assert(offsetof(DebugInformationOptions, next) == 4);
static_assert(sizeof(DebugInformationOptions) == 8);

class DebugInformation {
public:
    static void DescribeFunction(Value* function, DebugInformationRecord* record);
    static void DescribeTailCall(
        DebugInformationRecord* record, ValueStack* const volatile& stateCell);
    static int FillOptions(Value* function, CallFrame* frame,
                           DebugInformationRecord* record, DebugInformationOptions* options);
    static int __attribute__((naked, noipa)) Query(
        ValueStack* state, const char* options, DebugInformationRecord* record);

private:
    static int QueryIncoming(volatile unsigned* arguments);
};

}  // namespace nfs::lua
