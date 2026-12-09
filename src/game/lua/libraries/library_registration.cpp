#include "game/lua/strings/interned_string.h"
#include "game/lua/libraries/library_registration.h"
#include "game/lua/libraries/library_tables.h"
#include "game/lua/state/value_stack.h"
#include "game/lua/memory/closure.h"
#include "game/lua/tables/table_access.h"

namespace nfs::lua {

namespace {
unsigned Address(const void* value) { return reinterpret_cast<unsigned>(value); }
int Signed(unsigned value) { return __builtin_bit_cast(int, value); }
Value* Offset(Value* value, unsigned bytes) {
    return reinterpret_cast<Value*>(Address(value) + bytes);
}
volatile ValueStack& Stack(ValueStack* state) { return *state; }
volatile Value& Slot(Value* value) { return *value; }
void Copy(Value* target, const Value* source) {
    const auto* from = static_cast<const volatile Value*>(source);
    Slot(target).kind = from->kind;
    Slot(target).payload = from->payload;
}
unsigned Length(const char* text) {
    const auto* scan = reinterpret_cast<const volatile unsigned char*>(text);
    unsigned count = 0;
    while (scan[count] != 0) ++count;
    return count;
}

class FunctionRegistration {
public:
    FunctionRegistration(ValueStack* state, const char* nameSpace,
                         volatile unsigned* cells)
        : state_(state), nameSpace_(nameSpace), cells_(cells) {}

    void Run() {
        LibraryTables::EnsureNamespace(state_, nameSpace_);
        PushClosure();
        AssignClosure();
    }
private:
    void PushClosure() {
        state_->PushString(reinterpret_cast<const char*>(cells_[0]));
        NativeClosure* const closure = NativeClosure::Create(state_, 0);
        closure->function = reinterpret_cast<void*>(cells_[1]);
        Value* const top = Stack(state_).top;
        Slot(top).payload = Address(closure);
        Slot(top).kind = 6;
        above_ = Offset(Stack(state_).top, 8u);
        Stack(state_).top = above_;
    }
    void AssignClosure() {
        Value* const table = nameSpace_ != nullptr
            ? Offset(above_, -24u) : &state_->globals;
        TableWriteArguments assignment{state_, Address(table),
            Offset(above_, -16u), Offset(above_, -8u)};
        TableAccess::Set(assignment);
        Stack(state_).top = Offset(Stack(state_).top,
            nameSpace_ != nullptr ? -24u : -16u);
    }

    ValueStack* volatile state_;
    const char* const nameSpace_;
    volatile unsigned* const cells_;
    Value* above_ = nullptr;
};

class IncomingRegistration {
public:
    explicit IncomingRegistration(volatile unsigned* cells) : cells_(cells) {}
    ValueStack* State() const { return reinterpret_cast<ValueStack*>(cells_[0]); }
    const char* Name() const { return reinterpret_cast<const char*>(cells_[1]); }
    int Upvalues() const { return Signed(cells_[3]); }
    int TableIndex() const { return Signed(cells_[1]); }
    const LibraryFunction* Functions() const {
        return reinterpret_cast<const LibraryFunction*>(cells_[2]);
    }
    void PublishTableIndex(int index) { cells_[1] = static_cast<unsigned>(index); }
    void PublishFunctions(const LibraryFunction* functions) {
        cells_[2] = Address(functions);
    }
private:
    volatile unsigned* cells_;
};

class RegistrationSession {
public:
    explicit RegistrationSession(volatile unsigned* cells)
        : incoming_(cells), state_(incoming_.State()) {}

    ValueStack* Run() {
        PrepareNamespace();
        entry_ = incoming_.Functions();
        const char* name = EntryName();
        if (name != nullptr) {
            tableIndex_ = Signed(0xfffffffdu - static_cast<unsigned>(incoming_.Upvalues()));
            incoming_.PublishTableIndex(tableIndex_);
            do {
                PushName(name);
                int count = incoming_.Upvalues();
                if (count > 0) {
                    CopyUpvalues(count);
                    entry_ = incoming_.Functions();
                    count = incoming_.Upvalues();
                }
                NativeClosure::Push(state_,
                    reinterpret_cast<void*>(EntryCallback()), count);
                StoreClosure();
                entry_ = reinterpret_cast<const LibraryFunction*>(Address(entry_) + 8u);
                name = EntryName();
                incoming_.PublishFunctions(entry_);
            } while (name != nullptr);
        }
        const int index = Signed(0xffffffffu - static_cast<unsigned>(incoming_.Upvalues()));
        return state_->SetTop(index);
    }
private:
    void PrepareNamespace() {
        const char* const name = incoming_.Name();
        if (name == nullptr) return;
        LibraryTables::EnsureNamespace(state_, name);
        const int index = Signed(0xffffffffu - static_cast<unsigned>(incoming_.Upvalues()));
        state_->Insert(index);
    }
    const char* EntryName() const {
        return static_cast<const volatile LibraryFunction*>(entry_)->name;
    }
    auto EntryCallback() const -> int (*)(void*) {
        return static_cast<const volatile LibraryFunction*>(entry_)->callback;
    }
    void PushName(const char* name) {
        const unsigned length = Length(name);
        Value* const target = Stack(state_).top;
        Slot(target).kind = 4;
        void* const text = InternedString::Intern(state_, name, length);
        Slot(target).payload = Address(text);
        Stack(state_).top = Offset(Stack(state_).top, 8u);
    }
    // These are the original unchecked registration indices, rather than
    // the public API's bounded lookup. The moving top is held for each copy.
    Value* Locate(int index, Value* top, bool copying) {
        const unsigned scaled = static_cast<unsigned>(index) * 8u;
        if (index > 0) return Offset(Stack(state_).base, scaled - 8u);
        if (index > -10000) {
            return Offset(copying ? top : Stack(state_).top, scaled);
        }
        if (index == -10001) return &state_->globals;
        if (index == -10000) return &Stack(state_).shared->registry;

        Value* const base = Stack(state_).base;
        const unsigned closure = Slot(Offset(base, -8u)).payload;
        const unsigned count = *reinterpret_cast<const volatile unsigned char*>(closure + 7u);
        const int wanted = Signed(static_cast<unsigned>(-10001) - static_cast<unsigned>(index));
        // Only the upvalue-copy walk reloads this overlapping original cell.
        if (copying) tableIndex_ = incoming_.TableIndex();
        if (wanted > static_cast<int>(count)) return nullptr;
        return reinterpret_cast<Value*>(closure + static_cast<unsigned>(wanted) * 8u + 8u);
    }
    void CopyUpvalues(int count) {
        const int index = Signed(0xffffffffu - static_cast<unsigned>(count));
        Value* top = Stack(state_).top;
        do {
            Value* const source = Locate(index, top, true);
            Copy(top, source);
            top = Offset(Stack(state_).top, 8u);
            Stack(state_).top = top;
        } while (--count != 0);
    }
    void StoreClosure() {
        // The ordinary negative-index branch reads top before locating the
        // table; key/value addresses come from a separate, later top read.
        Value* const table = Locate(tableIndex_, nullptr, false);
        Value* const above = Stack(state_).top;
        TableWriteArguments arguments{state_, Address(table),
                                      Offset(above, -16u), Offset(above, -8u)};
        TableAccess::Set(arguments);
        Stack(state_).top = Offset(Stack(state_).top, -16u);
    }

    IncomingRegistration incoming_;
    ValueStack* volatile state_;
    const LibraryFunction* entry_ = nullptr;
    int tableIndex_ = 0;
};
}  // namespace

void LibraryRegistration::RegisterFunctionIncoming(
        ValueStack* state, const char* nameSpace, volatile unsigned* cells) {
    FunctionRegistration registration(state, nameSpace, cells);
    registration.Run();
}

void LibraryRegistration::RegisterFunction(ValueStack*, const char*, const char*, void*) {
    asm volatile("lea 12(%%esp),%%eax\n\tmov 4(%%esp),%%ecx\n\t"
                 "mov 8(%%esp),%%edx\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
                 : : "i"(&RegisterFunctionIncoming) : "memory");
}

void LibraryRegistration::RegisterFunctionEntry() {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
                 : : "i"(&RegisterFunctionIncoming) : "memory");
}

ValueStack* LibraryRegistration::OpenIncoming(volatile unsigned* arguments) {
    RegistrationSession session(arguments);
    return session.Run();
}

ValueStack* LibraryRegistration::Open(ValueStack*, const char*, const LibraryFunction*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&OpenIncoming) : "memory");
}
}  // namespace nfs::lua
