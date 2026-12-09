#include "game/lua/state/value_stack.h"

#include "core/hook.h"

namespace nfs::lua {
int PushFlag_60a020(ValueStack* state, unsigned char value) {
    return state->PushBooleanByte(value);
}

ValueStack* PushFlag_605ef0(ValueStack* state, const void* value) {
    return state->PushBooleanPointer(value);
}

void Push_605f20(ValueStack* state, void* pointer) {
    state->PushPointer(pointer);
}
// The accepted member's bool reply is promoted to the native full int.
int Equal_607520(const Value* first, const Value* second) {
    return first->RawEquals(*second) ? 1 : 0;
}

void* Reserve_605a60(void* state, int count) {
    auto* const stack = static_cast<ValueStack*>(state);
    return stack->SetTop(count);
}
void Remove_605ac0(void* state, int index) {
    auto* const stack = static_cast<ValueStack*>(state);
    stack->Remove(index);
}
void Insert_605b10(void* state, int index) {
    auto* const stack = static_cast<ValueStack*>(state);
    stack->Insert(index);
}
void Replace_605b60(void* state, int index) {
    auto* const stack = static_cast<ValueStack*>(state);
    stack->Replace(index);
}
void Push_605ba0(void* state, int index) {
    auto* const stack = static_cast<ValueStack*>(state);
    stack->Push(index);
}
void WriteZeroTag_605eb0(void* state) {
    auto* const stack = static_cast<ValueStack*>(state);
    stack->PushNil();
}
void WriteTag3_605ed0(void* state, unsigned bits) {
    auto* const stack = static_cast<ValueStack*>(state);
    stack->PushNumberBits(bits);
}
void PushString(void* state, const char* text) {
    auto* const stack = static_cast<ValueStack*>(state);
    stack->PushString(text);
}
void GetTable_60e250(void* state, int index) {
    auto* const stack = static_cast<ValueStack*>(state);
    stack->GetTable(index);
}
Value* SetTable_60e370(ValueStack* state, int index) {
    return state->SetTable(index);
}
void Call_613060(void* state, int arguments, int results) {
    auto* const stack = static_cast<ValueStack*>(state);
    stack->Call(arguments, results);
}
}

NFS_BIND_CODE(0x00605a60, nfs::lua::Reserve_605a60);
NFS_DIAGNOSTIC_CODE(0x00605a60, nfs::lua::Reserve_605a60);
NFS_BIND_CODE(0x00605ac0, nfs::lua::Remove_605ac0);
NFS_DIAGNOSTIC_CODE(0x00605ac0, nfs::lua::Remove_605ac0);
NFS_BIND_CODE(0x00605b10, nfs::lua::Insert_605b10);
NFS_DIAGNOSTIC_CODE(0x00605b10, nfs::lua::Insert_605b10);
NFS_BIND_CODE(0x00605b60, nfs::lua::Replace_605b60);
NFS_DIAGNOSTIC_CODE(0x00605b60, nfs::lua::Replace_605b60);
NFS_BIND_CODE(0x00605ba0, nfs::lua::Push_605ba0);
NFS_DIAGNOSTIC_CODE(0x00605ba0, nfs::lua::Push_605ba0);
NFS_BIND_CODE(0x00605eb0, nfs::lua::WriteZeroTag_605eb0);
NFS_DIAGNOSTIC_CODE(0x00605eb0, nfs::lua::WriteZeroTag_605eb0);
NFS_BIND_CODE(0x00605ed0, nfs::lua::WriteTag3_605ed0);
NFS_DIAGNOSTIC_CODE(0x00605ed0, nfs::lua::WriteTag3_605ed0);
NFS_BIND_CODE(0x00614e00, nfs::lua::PushString);
NFS_DIAGNOSTIC_CODE(0x00614e00, nfs::lua::PushString);
NFS_BIND_CODE(0x0060e250, nfs::lua::GetTable_60e250);
NFS_DIAGNOSTIC_CODE(0x0060e250, nfs::lua::GetTable_60e250);
NFS_BIND_CODE(0x0060e370, nfs::lua::SetTable_60e370);
NFS_DIAGNOSTIC_CODE(0x0060e370, nfs::lua::SetTable_60e370);
NFS_BIND_CODE(0x00613060, nfs::lua::Call_613060);
NFS_DIAGNOSTIC_CODE(0x00613060, nfs::lua::Call_613060);

NFS_BIND_CODE(0x00605f20, nfs::lua::Push_605f20);
NFS_DIAGNOSTIC_CODE(0x00605f20, nfs::lua::Push_605f20);
NFS_BIND_CODE(0x00607520, nfs::lua::Equal_607520);
NFS_DIAGNOSTIC_CODE(0x00607520, nfs::lua::Equal_607520);

NFS_BIND_CODE(0x00605ef0, nfs::lua::PushFlag_605ef0);
NFS_DIAGNOSTIC_CODE(0x00605ef0, nfs::lua::PushFlag_605ef0);

NFS_BIND_CODE(0x0060a020, nfs::lua::PushFlag_60a020);
NFS_DIAGNOSTIC_CODE(0x0060a020, nfs::lua::PushFlag_60a020);
