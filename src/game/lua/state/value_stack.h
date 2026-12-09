#pragma once

#include <cstddef>

namespace nfs::lua {

struct __attribute__((may_alias)) Value {
    unsigned kind;
    unsigned payload;

    void CopyFrom(const Value* source);
    bool RawEquals(const Value& other) const;
    // Reads the stored VM tag without the absent-value (-1) stack case.
    static const char* KindLabel(unsigned kind);
};
static_assert(sizeof(Value) == 8);
static_assert(offsetof(Value, payload) == 4);

struct __attribute__((may_alias)) SharedValues {
    unsigned char unk_00[0x28];
    unsigned unk_28;
    Value registry;
};
static_assert(offsetof(SharedValues, registry) == 0x2c);

// Only the stack-facing prefix of the interpreter state is modeled here.
// The interpreter retains ownership of the allocation and stack capacity.
struct __attribute__((may_alias)) ValueStack {
    unsigned char unk_00[8];
    Value* top;
    Value* base;
    SharedValues* shared;
    unsigned char unk_14[0x2c];
    Value globals;

    Value* Index(int index);
    Value* Find(int index);
    Value* PseudoIndex(int index);
    int Kind(int index);
    bool IsNativeFunction(int index);
    bool HasStringRepresentation(int index);
    bool IsUserData(int index);
    bool Boolean(int index);
    bool IsNumber(int index);
    float Number(int index);
    void MoveTo(ValueStack* destination, int count);
    // Signed count from the wrapped byte span between top and base.
    static int __attribute__((noipa)) Count(const ValueStack* state);
    static const char* KindName(int kind);

    ValueStack* SetTop(int count);
    void Remove(int index);
    void Insert(int index);
    void Replace(int index);
    void Push(int index);
    // The push reply is the original opaque EAX value, not the new top.
    unsigned PushValue(const Value* value);
    Value* StoreTopPair(bool tableOnStack);
    void PushNil();
    void PushPointer(void* pointer);
    ValueStack* PushBooleanPointer(const void* value);
    int PushBooleanByte(unsigned char value);
    void PushNumberBits(unsigned bits);
    void PushString(const char* text);
    void GetTable(int index);
    // Return the same fresh top pointer published after consuming key and value.
    Value* SetTable(int index);
    void Call(int arguments, int results);
};
static_assert(offsetof(ValueStack, top) == 8);
static_assert(offsetof(ValueStack, base) == 0xc);
static_assert(offsetof(ValueStack, shared) == 0x10);
static_assert(offsetof(ValueStack, globals) == 0x40);

}  // namespace nfs::lua
