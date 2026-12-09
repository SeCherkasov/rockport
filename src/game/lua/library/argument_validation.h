#pragma once

namespace nfs::lua {
struct ValueStack;
struct Value;

// Library argument checks retain their original caller's mutable argument cells.
class LibraryArgumentValidation {
public:
    static void __attribute__((naked, noipa)) CheckStack(
        ValueStack* state, int space, const char* message);
    static void CheckAny(ValueStack* state, int index);
    static int __attribute__((naked, noipa)) RejectArgument(
        ValueStack* state, int index, const char* detail);
    static void __attribute__((naked, noipa)) RejectType(
        ValueStack* state, int index, const char* expected);
    static const char* __attribute__((force_align_arg_pointer)) CheckString(
        ValueStack* state, int index, unsigned* length);
    static const char* __attribute__((force_align_arg_pointer)) StringOrDefault(
        ValueStack* state, int index, const char* fallback, unsigned* length);
    static void RejectTag(ValueStack* state, int index, int expectedKind);
    static void __attribute__((naked, noipa)) CheckType(
        ValueStack* state, int index, int expectedKind);

private:
    static Value* ResolveStringValue(ValueStack* state, int index);
    static const char* ConvertStringValue(ValueStack* state, Value* value);
    static const char* FinishStringCheck(ValueStack* state, int index,
                                        unsigned* length, const char* text);
    static const char* PublishDefaultString(const char* fallback, unsigned* length);
    static void CheckStackIncoming(volatile unsigned* arguments);
    static int RejectArgumentIncoming(volatile unsigned* arguments);
    static void RejectTypeIncoming(volatile unsigned* arguments);
    static void CheckTypeIncoming(volatile unsigned* arguments);
};
}  // namespace nfs::lua
