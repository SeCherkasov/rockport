#pragma once

#include "game/lua/memory/function_prototype.h"

namespace nfs::lua {
struct DebugInformationRecord;

// Script-visible captured values and local names at a stopped instruction.
class VariableInspection {
public:
    // Search global-table keys from the last hash node for a string value.
    static const char* __attribute__((noipa, force_align_arg_pointer)) FindGlobalName(
        ValueStack* state, const Value* key);
    // Original register entry: state in EAX, key in ESI, no stack arguments.
    static const char* __attribute__((naked, noipa)) FindGlobalNameIncoming();

    // Consume the top value and assign it to a named stopped-frame local.
    static const char* __attribute__((naked, noipa)) SetLocal(
        ValueStack* state, const DebugInformationRecord* record, int number);

    static const char* __attribute__((naked, noipa)) PushLocal(
        ValueStack* state, const DebugInformationRecord* record, int number);
    static const char* __attribute__((naked, noipa)) PushUpvalue(
        ValueStack* state, int index, int number);
    static const char* __attribute__((naked, noipa)) SetUpvalue(
        ValueStack* state, int index, int number);
    static const char* __attribute__((naked, noipa)) FindLocal(
        const FunctionPrototype* prototype, int number, int instruction);
};

}  // namespace nfs::lua
