#include "game/lua/state/metamethod_assignment.h"
#include "game/lua/state/call_frame_storage.h"
#include "game/lua/state/call_execution.h"

namespace nfs::lua {
namespace {
struct __attribute__((may_alias)) AssignmentStack {
    unsigned char unknown00[8];
    Value* volatile top;
    unsigned char unknown0c[12];
    Value* volatile limit;
};
static_assert(offsetof(AssignmentStack, top) == 8);
static_assert(offsetof(AssignmentStack, limit) == 0x18);
AssignmentStack& Stack(ValueStack* state) {
    return *reinterpret_cast<AssignmentStack*>(state);
}
const volatile Value& Read(const Value* value) { return *value; }
volatile Value& Write(Value* value) { return *value; }
unsigned Bits(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
Value* Offset(Value* value, unsigned bytes) {
    return reinterpret_cast<Value*>(Bits(value) + bytes);
}
}

void MetamethodAssignment::PrepareArguments(ValueStack* state, const Value* method,
    const Value* subject, const Value* key, const Value* value) {
    // Native holds these two kinds before reading their destination cursor.
    // Each payload remains a fresh read after publishing its corresponding kind.
    const unsigned methodKind = Read(method).kind;
    Value* target = Stack(state).top;
    Write(target).kind = methodKind;
    Write(target).payload = Read(method).payload;

    target = Offset(Stack(state).top, 8);
    Write(target).kind = Read(subject).kind;
    Write(target).payload = Read(subject).payload;

    const unsigned keyKind = Read(key).kind;
    target = Offset(Stack(state).top, 16);
    Write(target).kind = keyKind;
    Write(target).payload = Read(key).payload;

    target = Offset(Stack(state).top, 24);
    Write(target).kind = Read(value).kind;
    Write(target).payload = Read(value).payload;
}

void MetamethodAssignment::MakeRoom(ValueStack* state) {
    const unsigned limit = Bits(Stack(state).limit);
    const unsigned top = Bits(Stack(state).top);
    if (__builtin_bit_cast(int, limit - top) <= 0x20)
        CallFrameStorage::GrowValues(state, 4);
}

void MetamethodAssignment::Invoke(ValueStack* state) {
    Value* const end = Offset(Stack(state).top, 0x20);
    Stack(state).top = end;
    CallExecution::Call(state, Offset(end, 0xffffffe0u), 0);
}

void MetamethodAssignment::Assign(ValueStack* state, const Value* method,
    const Value* subject, const Value* key, const Value* value) {
    PrepareArguments(state, method, subject, key, value);
    MakeRoom(state);
    Invoke(state);
}
}  // namespace nfs::lua
