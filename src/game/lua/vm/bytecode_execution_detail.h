#pragma once

#include "game/lua/vm/bytecode_execution.h"
#include "game/lua/memory/upvalue.h"
#include "game/lua/memory/closure.h"
#include "game/lua/memory/function_prototype.h"
#include "game/lua/memory/thread_storage.h"
#include "core/field.h"
#include "core/original.h"
#include "game/lua/original_data/objects.h"

namespace nfs::lua::bytecode {

using Byte = unsigned char;

template<class T> T& At(void* object, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<Byte*>(object) + offset);
}
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The execution-facing part of the existing 24-byte call record.
struct __attribute__((may_alias)) Frame {
    Byte* volatile base;
    Byte* volatile top;
    unsigned volatile status;
    const unsigned* volatile savedPC;
    const unsigned** volatile activePC;
    unsigned volatile tailCalls;
};
static_assert(sizeof(Frame) == sizeof(CallFrame));
static_assert(offsetof(Frame, status) == 8);
static_assert(offsetof(Frame, savedPC) == 0xc);
static_assert(offsetof(Frame, activePC) == 0x10);
static_assert(offsetof(Frame, tailCalls) == 0x14);

// Only fields used by luaV_execute, not a new complete state allocation.
struct __attribute__((may_alias)) State {
    Byte unk_00[8];
    Byte* volatile top;
    Byte* volatile base;
    Byte* volatile shared;
    Frame* volatile current;
    Byte unk_18[0x18];
    Byte volatile hookMask;
    Byte unk_31[7];
    int volatile hookCount;
    Byte unk_3c[8];
    Byte* volatile globalsTable;
    Upvalue* volatile openUpvalues;
};
static_assert(offsetof(State, top) == offsetof(ValueStack, top));
static_assert(offsetof(State, base) == offsetof(ValueStack, base));
static_assert(offsetof(State, shared) == offsetof(ValueStack, shared));
static_assert(offsetof(State, current) == offsetof(ThreadStorage, current));
static_assert(offsetof(State, hookMask) == 0x30);
static_assert(offsetof(State, hookCount) == 0x38);
static_assert(offsetof(State, globalsTable) == 0x44);
static_assert(offsetof(State, openUpvalues) == 0x48);

// Instruction fields keep the native unsigned extraction and RK threshold.
class Instruction {
public:
    explicit Instruction(unsigned word) : word_(word) {}
    unsigned Word() const { return word_; }
    unsigned Opcode() const { return word_ & 0x3fu; }
    unsigned A() const { return word_ >> 24; }
    unsigned B() const { return (word_ >> 15) & 0x1ffu; }
    unsigned C() const { return (word_ >> 6) & 0x1ffu; }
    unsigned Bx() const { return (word_ >> 6) & 0x3ffffu; }
private:
    unsigned word_;
};

struct Operands {
    Instruction instruction;
    Byte* base;
    Byte* destination;
    Byte* left;
    Byte* right;

    Operands(Instruction code, Byte* stackBase, Byte* constants)
        : instruction(code), base(stackBase),
          destination(stackBase + code.A() * 8u),
          left(code.B() < 250u ? stackBase + code.B() * 8u
                              : constants + (code.B() - 250u) * 8u),
          right(code.C() < 250u ? stackBase + code.C() * 8u
                               : constants + (code.C() - 250u) * 8u) {}
};

inline void CopyValue(Byte* destination, const Byte* source) {
    At<volatile unsigned>(destination, 0) =
        *reinterpret_cast<const volatile unsigned*>(source);
    StoreWord<unsigned>(destination, 4,
        *reinterpret_cast<const volatile unsigned*>(source + 4));
}
inline void SetNumber(Byte* destination, float number) {
    At<unsigned>(destination, 0) = 3;
    StoreWord<float>(destination, 4, number);
}
inline Byte* NilValue() {
    return reinterpret_cast<Byte*>(NFS_AT(rdata_008A3C00,
        __builtin_offsetof(::nfs::copy::Rdata_008A3C00, field_5C)));
}

Byte* FindString(Byte* table, Byte* name);
void SetTable(Byte* state, Byte* object, Byte* key, Byte* value);
Byte* ReadIndex(Byte* state, Byte* object, Byte* key, int depth);
Byte* ReadNonTable(Byte* state, Byte* object, Byte* key, int depth);
void Arithmetic(Byte* state, Byte* left, Byte* right, Byte* destination, int event);
Byte* LookupNumber(Byte* table, int key);
Byte* LookupValue(Byte* table, Byte* key);
Byte* LookupAny(Byte* table, Byte* key);
void InvokeMethod(Byte* state, Byte* method, Byte* first, Byte* second);
int BinaryEvent(Byte* state, Byte* left, Byte* right, Byte* destination, int event);
int CompareEqual(Byte* state, Byte* left, Byte* right);
int CompareLess(Byte* state, Byte* left, Byte* right);
int CompareLessEqual(Byte* state, Byte* right, Byte* left);
void Concatenate(Byte* state, int count, int last);
void CallValue(Byte* state, Byte* function, int wanted);
void CloseAbove(Byte* state, Byte* level);
Byte* Intern(Byte* state, const char* text, unsigned length);
[[noreturn]] void RaiseLoopError(Byte* state, const char* message);

enum class Transition { Continue, EnterCall, ResumeFrame, Yield, Return };

class Execution {
public:
    explicit Execution(ValueStack* state) : state_(reinterpret_cast<Byte*>(state)) {}
    Value* Run();

private:
    State& Values() const { return *reinterpret_cast<State*>(state_); }
    ValueStack* Stack() const { return reinterpret_cast<ValueStack*>(state_); }
    Upvalue* ClosureUpvalue(unsigned index) const {
        return reinterpret_cast<Upvalue* const*>(closure_ + 1)[index];
    }
    void BindFrame();
    bool TraceInstruction();
    void ReadGlobal(const Operands&);
    void ReadTable(const Operands&);
    void CreateTable(const Operands&);
    bool ReadMethod(const Operands&);
    void Negate(const Operands&);
    void NumericFor(const Operands&);
    void GenericFor(const Operands&);
    void PrepareGenericFor(const Operands&);
    bool WriteList(const Operands&);
    void CloseValues(Byte* level, bool returning);
    void CreateClosure(const Operands&);
    Transition Call(const Operands&);
    Transition Return(const Operands&, Value*& first);

    Byte* state_;
    // The frame borrows this exact cell, including while hooks/calls run.
    const unsigned* pc_;
    LuaClosure* closure_;
    Byte* constants_;
};

}  // namespace nfs::lua::bytecode
