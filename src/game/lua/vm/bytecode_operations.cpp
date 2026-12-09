#include "game/lua/tables/table_key_lookup.h"
#include "game/lua/debug/value_diagnostics.h"
#include "game/lua/vm/bytecode_execution_detail.h"
#include "game/lua/memory/block_allocator.h"
#include "game/lua/values/scalar_text_conversion.h"
#include "game/lua/tables/table_insertion.h"
#include "game/lua/tables/table_resizing.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/lua/tables/table_access.h"
#include "game/lua/values/value_arithmetic.h"
#include "game/lua/values/value_comparison.h"
#include "game/lua/values/value_ordering.h"
#include "game/lua/values/binary_metamethod_event.h"
#include "game/lua/strings/value_concatenation.h"
#include "game/lua/strings/interned_string.h"
#include "game/lua/state/call_execution.h"
#include "game/lua/state/metamethod_invocation.h"
#include "game/lua/errors/runtime_error.h"

namespace nfs::lua::bytecode {

Byte* FindString(Byte* table, Byte* name) {
    const unsigned mask = (1u << (At<Byte>(table, 7) & 31u)) - 1u;
    Byte* node = At<Byte*>(table, 0x10) +
        (mask & At<unsigned>(name, 8)) * 0x14u;
    do {
        if (At<unsigned>(node, 0) == 4 && At<Byte*>(node, 4) == name) {
            return node;
        }
        node = At<Byte*>(node, 0x10);
    } while (node != nullptr);
    return nullptr;
}

Byte* LookupNumber(Byte* table, int key) {
    return reinterpret_cast<Byte*>(TableKeyLookup::FindInteger(reinterpret_cast<TableStorage*>(table), key));
}
Byte* LookupValue(Byte* table, Byte* key) {
    return reinterpret_cast<Byte*>(TableKeyLookup::Lookup(
        reinterpret_cast<TableStorage*>(table), reinterpret_cast<const Value*>(key)));
}
Byte* LookupAny(Byte* table, Byte* key) {
    return reinterpret_cast<Byte*>(TableKeyLookup::Find(
        reinterpret_cast<TableStorage*>(table), reinterpret_cast<const Value*>(key)));
}
Byte* ReadIndex(Byte* state, Byte* object, Byte* key, int depth) {
    const TableReadArguments arguments{reinterpret_cast<ValueStack*>(state),
        reinterpret_cast<Value*>(object), reinterpret_cast<Value*>(key), depth};
    return reinterpret_cast<Byte*>(const_cast<Value*>(
        TableAccess::GetTableIndex(arguments)));
}
Byte* ReadNonTable(Byte* state, Byte* object, Byte* key, int depth) {
    const NonTableReadArguments arguments{reinterpret_cast<Value*>(key), depth};
    return reinterpret_cast<Byte*>(const_cast<Value*>(TableAccess::GetNonTable(
        reinterpret_cast<ValueStack*>(state), reinterpret_cast<Value*>(object),
        arguments)));
}
void SetTable(Byte* state, Byte* object, Byte* key, Byte* value) {
    TableWriteArguments arguments{reinterpret_cast<ValueStack*>(state),
        reinterpret_cast<unsigned>(object), reinterpret_cast<Value*>(key),
        reinterpret_cast<Value*>(value)};
    TableAccess::Set(arguments);
}
void Arithmetic(Byte* state, Byte* left, Byte* right, Byte* destination, int event) {
    const ArithmeticArguments arguments{reinterpret_cast<Value*>(right), event};
    ValueArithmetic::Execute(reinterpret_cast<Value*>(left),
        reinterpret_cast<Value*>(destination), reinterpret_cast<ValueStack*>(state),
        arguments);
}
void InvokeMethod(Byte* state, Byte* method, Byte* first, Byte* second) {
    MetamethodInvocation::InvokeBinary(reinterpret_cast<ValueStack*>(state),
        reinterpret_cast<Value*>(method), reinterpret_cast<Value*>(first),
        reinterpret_cast<Value*>(second));
}
int BinaryEvent(Byte* state, Byte* left, Byte* right, Byte* destination, int event) {
    return BinaryMetamethodEvent::Run(reinterpret_cast<ValueStack*>(state),
        reinterpret_cast<Value*>(left), reinterpret_cast<Value*>(right),
        reinterpret_cast<Value*>(destination), static_cast<unsigned>(event));
}
int CompareEqual(Byte* state, Byte* left, Byte* right) {
    const ValueEqualityArguments arguments{reinterpret_cast<ValueStack*>(state),
        reinterpret_cast<Value*>(left), reinterpret_cast<Value*>(right)};
    return ValueComparison::Equal(arguments);
}
int CompareLess(Byte* state, Byte* left, Byte* right) {
    const OrderingComparisonArguments arguments{reinterpret_cast<ValueStack*>(state),
        reinterpret_cast<Value*>(left), reinterpret_cast<Value*>(right)};
    return ValueOrdering::LessThan(arguments);
}
int CompareLessEqual(Byte* state, Byte* right, Byte* left) {
    const OrderingStateArgument argument{reinterpret_cast<ValueStack*>(state)};
    return ValueOrdering::LessEqual(reinterpret_cast<Value*>(left),
        reinterpret_cast<Value*>(right), argument);
}
void Concatenate(Byte* state, int count, int last) {
    ValueConcatenation::Run(reinterpret_cast<ValueStack*>(state), count, last);
}
void CallValue(Byte* state, Byte* function, int wanted) {
    CallExecution::Call(reinterpret_cast<ValueStack*>(state),
        reinterpret_cast<Value*>(function), wanted);
}
void CloseAbove(Byte* state, Byte* level) {
    OpenUpvalues::CloseAbove(reinterpret_cast<ValueStack*>(state),
        reinterpret_cast<Value*>(level));
}
Byte* Intern(Byte* state, const char* text, unsigned length) {
    return reinterpret_cast<Byte*>(InternedString::Intern(
        reinterpret_cast<ValueStack*>(state), text, length));
}
[[noreturn]] void RaiseLoopError(Byte* state, const char* message) {
    RuntimeError::Format(reinterpret_cast<ValueStack*>(state), message);
}

void Execution::ReadGlobal(const Operands& operands) {
    Byte* const L = state_;
    const unsigned a = operands.instruction.A();
    const unsigned bx = operands.instruction.Bx();
    const unsigned raoff = a * 8u;
    Byte* const ra = operands.destination;
    // 0x0060EB45 GETGLOBAL
    unsigned char* const rb = constants_ + bx * 8u;
    unsigned char* const node = FindString(
        reinterpret_cast<Byte*>(closure_->environment.payload), At<unsigned char*>(rb, 0x4));
    if (node != nullptr && At<int>(node, 0x8) != 0) {
        CopyValue(ra, node + 0x8);
        return;
    }
    // 0x0060EB91: the __index method of the environment's
    // metatable, cached absent by bit 0 of its flags (+0x06).
    unsigned char* const env = reinterpret_cast<Byte*>(&closure_->environment);
    unsigned char* const meta =
        At<unsigned char*>(At<unsigned char*>(env, 0x4), 0x8);
    unsigned char* method = nullptr;
    if ((At<unsigned char>(meta, 0x6) & 0x1) == 0) {
        unsigned char* const found = FindString(
            meta, At<unsigned char*>(Values().shared,
                                     0x54));
        if (found == nullptr || At<int>(found, 0x8) == 0) {
            At<unsigned char>(meta, 0x6) |= 0x1;
        } else {
            method = found + 0x8;
        }
    }
    unsigned char* value;
    if (method == nullptr) {
        value = NilValue();
    } else if (At<int>(method, 0x0) == 6) {
        InvokeMethod(L, method, env, rb);
        value = Values().top;
    } else if (At<int>(method, 0x0) == 5) {
        value = LookupValue(
            At<unsigned char*>(method, 0x4), rb);
        if (At<int>(value, 0x0) == 0) {
            value = ReadIndex(
                L, method, rb, 1);
        }
    } else {
        value = ReadNonTable(L, method, rb, 1);
    }
    CopyValue(Values().base + raoff, value);
}

void Execution::ReadTable(const Operands& operands) {
    Byte* const L = state_;
    const unsigned a = operands.instruction.A();
    const unsigned b = operands.instruction.B();
    const unsigned raoff = a * 8u;
    Byte* const base = operands.base;
    Byte* const ra = operands.destination;
    Byte* const rkc = operands.right;
    // 0x0060EC89 GETTABLE
    unsigned char* const rb = base + b * 8u;
    if (At<int>(rb, 0x0) != 5) {
        // 0x0060ED74
        unsigned char* const value = ReadNonTable(L, rb, rkc, 0);
        CopyValue(Values().base + raoff, value);
        return;
    }
    unsigned char* const table = At<unsigned char*>(rb, 0x4);
    unsigned char* value;
    const int keyType = At<int>(rkc, 0x0);
    if (keyType == 3) {
        // 0x0060ED14: an integral number goes to the array part.
        const int n = ::nfs::math::IntegerConversion::ToInt32(
            static_cast<long double>(At<float>(rkc, 0x4)));
        if (static_cast<long double>(At<float>(rkc, 0x4)) ==
            static_cast<long double>(n)) {
            value = LookupNumber(table, n);
        } else {
            value = LookupAny(table, rkc);
        }
    } else if (keyType == 4) {
        unsigned char* const node =
            FindString(table, At<unsigned char*>(rkc, 0x4));
        value = node != nullptr ? node + 0x8 : NilValue();
    } else {
        value = LookupAny(table, rkc);
    }
    if (At<int>(value, 0x0) != 0) {
        CopyValue(ra, value);
        return;
    }
    value = ReadIndex(L, rb, rkc, 0);
    CopyValue(Values().base + raoff, value);
}

void Execution::CreateTable(const Operands& operands) {
    const unsigned b = operands.instruction.B();
    // SHL uses the native five-bit count even for a noncanonical operand.
    const int arraySize = __builtin_bit_cast(int, (b & 7u) << ((b >> 3) & 31u));
    At<unsigned>(operands.destination, 0) = 5;
    TableStorage* const table = static_cast<TableStorage*>(BlockAllocator::Resize(
        Stack(), nullptr, 0, sizeof(TableStorage), 5));
    table->metatable = At<TableStorage*>(Values().shared, 0x38);
    table->cacheFlags = 0xff;
    table->array = nullptr;
    table->arrayCount = 0;
    table->hashExponent = 0;
    table->nodes = nullptr;
    table->array = static_cast<Value*>(BlockAllocator::Resize(
        Stack(), nullptr, 0, static_cast<unsigned>(arraySize) << 3, 6));
    for (int j = __builtin_bit_cast(int, table->arrayCount); j < arraySize; ++j) {
        table->array[j].kind = 0;
    }
    table->arrayCount = static_cast<unsigned>(arraySize);
    const volatile int exponent = static_cast<int>(operands.instruction.C());
    TableResizing::RebuildNodes(Stack(), table, exponent);
    StoreWord(operands.destination, 4, table);
}

bool Execution::ReadMethod(const Operands& operands) {
    Byte* const L = state_;
    const unsigned a = operands.instruction.A();
    const unsigned b = operands.instruction.B();
    const unsigned raoff = a * 8u;
    Byte* const base = operands.base;
    Byte* const ra = operands.destination;
    Byte* const rkc = operands.right;
    // 0x0060EF09 SELF
    unsigned char* const rb = base + b * 8u;
    if (At<int>(rkc, 0x0) != 4) {
        return false;  // 0x0060FB8D
    }
    CopyValue(ra + 8, rb);
    if (At<int>(rb, 0x0) != 5) {
        // 0x0060EFAF
        unsigned char* const value = ReadNonTable(L, rb, rkc, 0);
        CopyValue(Values().base + raoff, value);
        return true;
    }
    unsigned char* const node = FindString(
        At<unsigned char*>(rb, 0x4), At<unsigned char*>(rkc, 0x4));
    if (node != nullptr && At<int>(node, 0x8) != 0) {
        CopyValue(ra, node + 0x8);
        return true;
    }
    unsigned char* const value =
        ReadIndex(L, rb, rkc, 0);
    CopyValue(Values().base + raoff, value);
    return true;
}

void Execution::Negate(const Operands& operands) {
    Byte* const L = state_;
    const unsigned b = operands.instruction.B();
    Byte* const base = operands.base;
    Byte* const ra = operands.destination;
    // 0x0060F239 UNM
    unsigned char* const rb = base + b * 8u;
    unsigned temp[2];  // a value on the frame
    unsigned char* const tempAt =
        reinterpret_cast<unsigned char*>(temp);
    unsigned char* operand = nullptr;
    if (At<int>(rb, 0x0) == 3) {
        operand = rb;
    } else if (At<int>(rb, 0x0) == 4) {
        float number;
        if (ScalarTextConversion::ParseNumber(
                reinterpret_cast<const char*>(
                    At<unsigned char*>(rb, 0x4) + 0x10),
                &number) != 0) {
            unsigned bits;
            __builtin_memcpy(&bits, &number, sizeof bits);
            temp[0] = 3;
            temp[1] = bits;
            operand = tempAt;
        }
    }
    if (operand != nullptr) {
        SetNumber(ra, -At<float>(operand, 0x4));
        return;
    }
    // 0x0060F294: the __unm method, else the arithmetic error
    // (luaG_aritherror inlined) on the converted value or rb.
    temp[0] = 0;
    if (BinaryEvent(L, rb, tempAt, ra, 10) != 0) {
        return;
    }
    unsigned char* culprit = tempAt;
    if (At<int>(rb, 0x0) != 3) {
        float unused;
        if (At<int>(rb, 0x0) != 4 ||
            ScalarTextConversion::ParseNumber(
                reinterpret_cast<const char*>(
                    At<unsigned char*>(rb, 0x4) + 0x10),
                &unused) == 0) {
            culprit = rb;
        }
    }
    ValueDiagnostics::RaiseTypeError(
        reinterpret_cast<ValueStack*>(L), reinterpret_cast<const Value*>(culprit), reinterpret_cast<const char*>(NFS_AT(rdata_008A41E4)));
}

// Ordered comparisons and the F32 sum are observable x87 behavior here.
// Keep the arithmetic boundary small; conversion/error handling stays C++.
bool __attribute__((noipa, optimize("no-omit-frame-pointer")))
AdvanceNumericFor(const Value* index, const Value* step, const Value* limit,
                  float* next) {
    unsigned answer;
    unsigned bound;
    asm volatile("mov %5,%%edx\n\tflds 4(%%esi)\n\tmov 4(%%ebx),%%eax\n\tmov %%eax,%1\n\t"
                 "fld %%st(0)\n\tfadds 4(%%edi)\n\tfstps (%%edx)\n\t"
                 "fldz\n\tfxch %%st(1)\n\tfcompp\n\tfnstsw %%ax\n\tmov %%ah,%%cl\n\t"
                 "flds (%%edx)\n\tfcomps %1\n\tfnstsw %%ax\n\t"
                 "test $0x41,%%cl\n\tjnz 1f\n\ttest $0x41,%%ah\n\tsetpo %%al\n\tjmp 2f\n\t"
                 "1: test $1,%%ah\n\tsetz %%al\n\t2: movzbl %%al,%%eax"
                 : "=&a"(answer), "=m"(bound)
                 : "D"(index), "S"(step), "b"(limit), "m"(next)
                 : "ecx", "edx", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return answer != 0;
}

void Execution::NumericFor(const Operands& operands) {
    Byte* const L = state_;
    const unsigned bx = operands.instruction.Bx();
    Byte* const ra = operands.destination;
    // 0x0060F5F6 FORLOOP
    unsigned char* limit = ra + 0x8;
    unsigned char* step = ra + 0x10;
    if (At<int>(ra, 0x0) != 3) {
        RaiseLoopError(
            L, reinterpret_cast<const char*>(NFS_AT(rdata_008A42B8)));
    }
    if (At<int>(limit, 0x0) != 3) {
        float number;
        if (At<int>(limit, 0x0) == 4 &&
            ScalarTextConversion::ParseNumber(
                reinterpret_cast<const char*>(
                    At<unsigned char*>(limit, 0x4) + 0x10),
                &number) != 0) {
            unsigned bits;
            __builtin_memcpy(&bits, &number, sizeof bits);
            At<int>(limit, 0x0) = 3;
            ::nfs::StoreWord<unsigned>(limit, 0x4, bits);
        } else {
            RaiseLoopError(
                L, reinterpret_cast<const char*>(NFS_AT(rdata_008A4298)));
        }
    }
    if (At<int>(step, 0x0) != 3) {
        float number;
        if (At<int>(step, 0x0) == 4 &&
            ScalarTextConversion::ParseNumber(
                reinterpret_cast<const char*>(
                    At<unsigned char*>(step, 0x4) + 0x10),
                &number) != 0) {
            unsigned bits;
            __builtin_memcpy(&bits, &number, sizeof bits);
            At<int>(step, 0x0) = 3;
            ::nfs::StoreWord<unsigned>(step, 0x4, bits);
        } else {
            RaiseLoopError(
                L, reinterpret_cast<const char*>(NFS_AT(rdata_008A427C)));
        }
    }
    float next;
    if (AdvanceNumericFor(reinterpret_cast<Value*>(ra),
                          reinterpret_cast<Value*>(step),
                          reinterpret_cast<Value*>(limit), &next)) {
        pc_ += static_cast<int>(bx) - 0x1ffff;
        ::nfs::StoreWord<float>(ra, 0x4, next);
    }
}

void Execution::GenericFor(const Operands& operands) {
    Byte* const L = state_;
    const unsigned a = operands.instruction.A();
    const unsigned c = operands.instruction.C();
    Byte* const ra = operands.destination;
    // 0x0060F72F TFORLOOP
    int count = static_cast<int>(c) + 1;
    unsigned char* const callBase = ra + count * 8 + 0x10;
    At<int>(callBase, 0x0) = At<int>(ra, 0x0);
    ::nfs::StoreWord<unsigned>(callBase, 0x4, At<unsigned>(ra, 0x4));
    At<int>(callBase, 0x8) = At<int>(ra, 0x8);
    ::nfs::StoreWord<unsigned>(callBase, 0xc, At<unsigned>(ra, 0xc));
    At<int>(callBase, 0x10) = At<int>(ra, 0x10);
    ::nfs::StoreWord<unsigned>(callBase, 0x14,
                               At<unsigned>(ra, 0x14));
    Values().top = callBase + 0x18;
    CallValue(L, callBase, count);
    Values().top = Values().current->top;
    unsigned char* const first =
        Values().base + a * 8u + 0x10;
    unsigned char* const results = first + count * 8;
    do {
        --count;
        CopyValue(first + count * 8, results + count * 8);
    } while (count > 0);
    if (At<int>(first, 0x0) != 0) {
        pc_ += static_cast<int>((*pc_ >> 6) & 0x3ffffu) - 0x1fffe;
    } else {
        ++pc_;
    }
}

void Execution::PrepareGenericFor(const Operands& operands) {
    Byte* const L = state_;
    const unsigned bx = operands.instruction.Bx();
    Byte* const ra = operands.destination;
    // 0x0060F7B7 TFORPREP
    if (At<int>(ra, 0x0) == 5) {
        At<int>(ra, 0x8) = 5;
        ::nfs::StoreWord<unsigned>(ra, 0xc, At<unsigned>(ra, 0x4));
        Byte* const name = Intern(
            L, reinterpret_cast<const char*>(NFS_AT(rdata_008A4274)), 4);
        unsigned char* const node =
            FindString(Values().globalsTable, name);
        CopyValue(ra, node != nullptr ? node + 8 : NilValue());
    }
    pc_ += static_cast<int>(bx) - 0x1ffff;
}

bool Execution::WriteList(const Operands& operands) {
    const unsigned i = operands.instruction.Word();
    const unsigned bx = operands.instruction.Bx();
    Byte* const ra = operands.destination;
    // 0x0060F837 SETLIST, SETLISTO
    if (At<int>(ra, 0x0) != 5) {
        return false;  // 0x0060FB8D
    }
    unsigned char* const table = At<unsigned char*>(ra, 0x4);
    int count;
    if ((i & 0x3fu) == 31) {
        count = static_cast<int>(bx & 0x1fu) + 1;
    } else {
        count = (static_cast<int>(Values().top - ra)
                 >> 3) - 1;
        Values().top = Values().current->top;
    }
    if (count <= 0) {
        return true;
    }
    int key = count + static_cast<int>(bx & ~0x1fu);
    do {
        Byte* slot = LookupNumber(table, key);
        if (slot == NilValue()) {
            unsigned number[2];
            volatile float asFloat = static_cast<float>(key);
            ::nfs::StoreWord<float>(number, 0x4, asFloat);
            number[0] = 3;
            slot = reinterpret_cast<unsigned char*>(TableInsertion::Insert(
                Stack(), reinterpret_cast<TableStorage*>(table),
                reinterpret_cast<const Value*>(number)));
        }
        CopyValue(slot, ra + count * 8);
        --key;
        --count;
    } while (count > 0);
    return true;
}

void Execution::CreateClosure(const Operands& operands) {
    FunctionPrototype* const prototype =
        closure_->prototype->nested[operands.instruction.Bx()];
    const unsigned count = At<Byte>(prototype, 0x44);
    LuaClosure* const closure = static_cast<LuaClosure*>(BlockAllocator::Resize(
        Stack(), nullptr, 0, count * 4u + sizeof(LuaClosure), 12));
    closure->header.isNative = 0;
    // Environment words are read separately, after allocation, as in the VM.
    volatile Value& environment = closure->environment;
    const volatile Value& sourceEnvironment = closure_->environment;
    environment.kind = sourceEnvironment.kind;
    environment.payload = sourceEnvironment.payload;
    closure->header.upvalueCount = static_cast<Byte>(count);
    closure->prototype = prototype;
    Upvalue** into = reinterpret_cast<Upvalue**>(closure + 1);
    for (unsigned left = count; left != 0; --left) {
        const Instruction capture(*pc_);
        Upvalue* up;
        if (capture.Opcode() == 4) {
            up = ClosureUpvalue(capture.B());
        } else {
            Value* const level = reinterpret_cast<Value*>(
                operands.base + capture.B() * 8u);
            Upvalue* volatile* link = &Values().openUpvalues;
            up = *link;
            for (;;) {
                if (up == nullptr || up->value < level) {
                    up = static_cast<Upvalue*>(BlockAllocator::Resize(
                        Stack(), nullptr, 0, sizeof(Upvalue), 13));
                    up->kind = 10;
                    up->mark = 1;
                    up->value = level;
                    up->next = *link;
                    *link = up;
                    break;
                }
                if (up->value == level) break;
                link = &up->next;
                up = *link;
            }
        }
        *into++ = up;
        ++pc_;
    }
    At<unsigned>(operands.destination, 0) = 6;
    StoreWord(operands.destination, 4, closure);
}

}  // namespace nfs::lua::bytecode
