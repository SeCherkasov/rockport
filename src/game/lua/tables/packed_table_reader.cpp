#include "game/lua/strings/packed_identifier_codec.h"
#include "game/lua/values/scalar_text_conversion.h"
#include "game/lua/bindings/user_data_bindings.h"
#include "game/lua/tables/packed_table_reader.h"
#include "game/lua/tables/table_access.h"
#include "game/lua/tables/table_storage.h"
#include "game/lua/values/object_associations.h"
#include "game/runtime/floating_point/double_classification.h"
#include "game/string/string.h"

namespace nfs { unsigned HashString(const char* text); }
namespace nfs::lua {
// Existing cdecl fronts retain physical packets where two calls overlap.
void PushString(void* state, const char* text);
int NextEntry_614060(void* state, void* table, void* key);

struct __attribute__((may_alias)) PackedTableReader::Arguments {
    ValueStack* volatile state;
    const unsigned char* volatile stream;
    union { volatile unsigned raw; volatile unsigned char rawBytes[4]; };
};
namespace {
unsigned Bits(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
template<class T> T* Offset(T* p, unsigned bytes) {
    return reinterpret_cast<T*>(Bits(p) + bytes);
}
volatile ValueStack& Stack(ValueStack* state) { return *state; }
volatile Value& Slot(Value* value) { return *value; }
unsigned ReadWord(const unsigned char* bytes) {
    const volatile unsigned char* p = bytes;
    const unsigned a = p[0], b = p[1], c = p[2], d = p[3];
    return a | (b << 8) | (c << 16) | (d << 24);
}

// Unpack's two words remain under PushString's two words until ADD16.
const unsigned char* __attribute__((noipa, optimize("no-omit-frame-pointer")))
ReadPackedText(ValueStack* state, const unsigned char* cursor) {
    unsigned char text[0x80];
    asm volatile("push %%edi\n\tpush %%ebx\n\tcall %P[unpack]\n\t"
        "add %%eax,%%ebx\n\tpush %%edi\n\tpush %%esi\n\t"
        "call %P[push]\n\tadd $16,%%esp"
        : "+b"(cursor)
        : "S"(state), "D"(text), [unpack] "i"(&PackedIdentifierCodec::Decode), [push] "i"(&PushString)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return cursor;
}
const unsigned char* __attribute__((noipa, optimize("no-omit-frame-pointer")))
ReadPlainText(ValueStack* state, const unsigned char* cursor) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    unsigned length;
    // Length runs with the PushString packet still pending.
    asm volatile("push %%edi\n\tpush %%esi\n\tcall %P[push]\n\t"
        "push %%edi\n\tcall %P[length]\n\tadd $12,%%esp"
        : "=a"(length)
        : "S"(state), "D"(cursor), [push] "i"(&PushString), [length] "i"(&str::Length)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return Offset(cursor, length + 1u);
}

// Native copies forward by DWORDs and then bytes, with allocation's two
// words pending through the copy and the following four hash-byte reads.
const unsigned char* __attribute__((noipa, optimize("no-omit-frame-pointer")))
ReadUserBlock(ValueStack* state, const unsigned char* cursor,
              unsigned length, unsigned* hash) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    asm volatile("push %[length]\n\tpush %[state]\n\tcall %P[allocate]\n\t"
        "mov %%eax,%%edi\n\tmov %[length],%%eax\n\tmov %%eax,%%ecx\n\t"
        "shr $2,%%ecx\n\tmov %%ebx,%%esi\n\trep movsl\n\t"
        "mov %%eax,%%ecx\n\tand $3,%%ecx\n\tadd %%eax,%%ebx\n\trep movsb\n\t"
        "mov %[hash],%%edi\n\tmov (%%ebx),%%al\n\tmov 1(%%ebx),%%dl\n\t"
        "mov 2(%%ebx),%%cl\n\tmov %%al,(%%edi)\n\tmov 3(%%ebx),%%al\n\t"
        "mov %%dl,1(%%edi)\n\tmov %%cl,2(%%edi)\n\tmov %%al,3(%%edi)\n\t"
        "add $8,%%esp\n\tadd $4,%%ebx"
        : "+b"(cursor)
        : [length] "m"(length), [state] "m"(state), [hash] "m"(hash),
          [allocate] "i"(&UserDataBindings::AllocateAndPush)
        : "eax", "ecx", "edx", "esi", "edi", "cc", "memory", "st", "st(1)",
          "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return cursor;
}
}  // namespace

unsigned __attribute__((optimize("no-omit-frame-pointer")))
PackedTableReader::ClassifyNumberBits(unsigned bits) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    unsigned answer;
    asm volatile("flds %[bits]\n\tsub $8,%%esp\n\tfstpl (%%esp)\n\t"
        "call %P[test]\n\tadd $8,%%esp\n\ttest %%eax,%%eax\n\tsetne %%al"
        : "=a"(answer)
        : [bits] "m"(bits), [test] "i"(&::nfs::runtime::DoubleClassification::IsNaN)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return answer;
}

PackedTableReader::PackedTableReader(ValueStack* state, Arguments* incoming,
        const unsigned char* begin, int depth)
    : state_(state), incoming_(incoming), begin_(begin), cursor_(begin), depth_(depth), keyDue_(1) {}

unsigned __attribute__((noipa, optimize("no-omit-frame-pointer")))
PackedTableReader::ReadInitialTag() {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    unsigned tag;
    asm volatile("push %%esi\n\tcall %P[create]\n\tmovzbl (%%edi),%%eax\n\tadd $4,%%esp"
        : "=a"(tag)
        : "S"(state_), "D"(cursor_), [create] "i"(&TableStorage::PushEmpty)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    cursor_ = Offset(cursor_, 1);
    keyDue_ = 1;
    return tag;
}
void PackedTableReader::PushWord(unsigned kind, unsigned payload) {
    Value* const slot = Stack(state_).top;
    Slot(slot).kind = kind;
    Slot(slot).payload = payload;
    Stack(state_).top = Offset(Stack(state_).top, 8);
}
bool PackedTableReader::ReadNumber(unsigned tag) {
    volatile unsigned word;
    if ((tag & 0x20u) != 0) {
        const int small = static_cast<signed char>(*static_cast<const volatile unsigned char*>(cursor_));
        cursor_ = Offset(cursor_, 1);
        asm volatile("fildl %[small]\n\tfstps %[word]"
            : [word] "=m"(word) : [small] "m"(small) : "st", "memory");
    } else {
        word = ReadWord(cursor_);
        cursor_ = Offset(cursor_, 4);
    }
    if ((ClassifyNumberBits(word) & 0xffu) != 0) return false;
    // Reload the rounded cell after the classification callback.
    PushWord(3, word);
    return true;
}
void PackedTableReader::ReadText(unsigned tag) {
    cursor_ = (tag & 0x20u) != 0
        ? ReadPackedText(state_, cursor_) : ReadPlainText(state_, cursor_);
}
unsigned __attribute__((noipa, optimize("no-omit-frame-pointer")))
PackedTableReader::CommitPair() {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    unsigned phase;
    Value* const top = Stack(state_).top;
    const volatile unsigned char* const phaseCell = &keyDue_;
    asm volatile("lea -8(%%edi),%%eax\n\tpush %%eax\n\t"
        "lea -16(%%edi),%%eax\n\tpush %%eax\n\tlea -24(%%edi),%%eax\n\t"
        "push %%eax\n\tpush %%esi\n\tcall %P[set]\n\t"
        "mov 8(%%esi),%%edx\n\tmov %[phase],%%eax\n\tmovzbl (%%eax),%%eax\n\t"
        "add $16,%%esp\n\tsub $16,%%edx\n\tmov %%edx,8(%%esi)"
        : "=a"(phase)
        : "S"(state_), "D"(top), [phase] "m"(phaseCell), [set] "i"(&TableAccess::SetEntry)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return phase;
}
unsigned __attribute__((noipa, optimize("no-omit-frame-pointer")))
PackedTableReader::HashStringKey() {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    unsigned hash;
    asm volatile("push $-2\n\tpush %%esi\n\tcall %P[text]\n\t"
        "push %%eax\n\tcall %P[hash]\n\tadd $12,%%esp"
        : "=a"(hash)
        : "S"(state_), [text] "i"(&ScalarTextConversion::Text), [hash] "i"(&nfs::HashString)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return hash;
}
bool PackedTableReader::ResolveUserData(unsigned hash) {
    const volatile SharedValues* const shared = Stack(state_).shared;
    const unsigned kind = shared->registry.kind;
    Value* top = Stack(state_).top;
    Slot(top).kind = kind;
    Slot(top).payload = shared->registry.payload;
    top = Offset(Stack(state_).top, 8);
    Stack(state_).top = top;
    Slot(top).kind = 0;
    Value* cursor = Offset(Stack(state_).top, 8);
    bool found = false;
    for (;;) {
        Value* const key = Offset(cursor, 0xfffffff8u);
        Stack(state_).top = cursor;
        auto* const table = *reinterpret_cast<void* volatile*>(Bits(cursor) - 12u);
        if (NextEntry_614060(state_, table, key) == 0) break;
        top = Offset(Stack(state_).top, 8);
        Value* const actualKey = Offset(top, 0xfffffff0u);
        Stack(state_).top = top;
        if (Bits(actualKey) != 0 && Slot(actualKey).kind == 4 && HashStringKey() == hash) {
            ObjectAssociations::SetMetatable(state_, -4);
            found = true;
            break;
        }
        cursor = Offset(Stack(state_).top, 0xfffffff8u);
    }
    top = Offset(Stack(state_).top, 0xfffffff8u);
    Stack(state_).top = top;
    top = Offset(top, 0xfffffff8u);
    Stack(state_).top = top;
    return found;
}
bool PackedTableReader::ReadUserData() {
    const unsigned length = *static_cast<const volatile unsigned char*>(cursor_);
    cursor_ = Offset(cursor_, 1);
    unsigned hash;
    cursor_ = ReadUserBlock(state_, cursor_, length, &hash);
    return hash == 0 || ResolveUserData(hash);
}
int __attribute__((noipa, optimize("no-omit-frame-pointer")))
PackedTableReader::ReadNested() {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    const volatile unsigned* const rawCell = &incoming_->raw;
    int consumed;
    asm volatile("mov %[raw],%%eax\n\tmov (%%eax),%%eax\n\tpush %%eax\n\t"
        "push %%edi\n\tpush %%esi\n\tcall %P[read]\n\t"
        "add $12,%%esp"
        : "=a"(consumed)
        : "S"(state_), "D"(cursor_), [raw] "m"(rawCell), [read] "i"(&Read)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return consumed;
}
bool PackedTableReader::ReadItems(unsigned tag) {
    while ((tag & 0x80u) != 0) {
        if (keyDue_ != ((tag >> 6) & 1u)) return false;
        const int kind = static_cast<signed char>(tag << 4) >> 4;
        switch (kind) {
        case 1: PushWord(1, (tag >> 4) & 1u); break;
        case 2:
            if (keyDue_ || incoming_->rawBytes[0] == 0) return false;
            {
                const unsigned word = ReadWord(cursor_);
                PushWord(2, word);
                cursor_ = Offset(cursor_, 4);
            }
            break;
        case 3: if (!ReadNumber(tag)) return false; break;
        case 4: ReadText(tag); break;
        case 5: {
            if (keyDue_) return false;
            const int consumed = ReadNested();
            if (consumed == 0) return false;
            cursor_ = Offset(cursor_, __builtin_bit_cast(unsigned, consumed));
            break;
        }
        case 7:
            if (keyDue_ || incoming_->rawBytes[0] == 0 || !ReadUserData()) return false;
            break;
        default: return false;
        }
        unsigned phase;
        if (kind == 2 || kind == 5 || kind == 7) {
            // These native arms jump past the phase test into CommitPair.
            phase = CommitPair();
        } else {
            phase = keyDue_;
            if (phase == 0) phase = CommitPair();
        }
        tag = *static_cast<const volatile unsigned char*>(cursor_);
        cursor_ = Offset(cursor_, 1);
        keyDue_ = static_cast<unsigned char>(phase == 0);
    }
    return keyDue_ != 0;
}
int PackedTableReader::ReadIncoming(Arguments* incoming, const unsigned char** savedBegin) {
    static_assert(sizeof(Arguments) == 12);
    static_assert(offsetof(Arguments, raw) == 8);
    const unsigned char* const stream = incoming->stream;
    *savedBegin = stream;
    if (stream == nullptr) return 0;
    ValueStack* const state = incoming->state;
    Value* const top = Stack(state).top;
    Value* const base = Stack(state).base;
    const int depth = __builtin_bit_cast(int, Bits(top) - Bits(base)) >> 3;
    PackedTableReader reader(state, incoming, stream, depth);
    const unsigned first = reader.ReadInitialTag();
    if (!reader.ReadItems(first)) {
        state->SetTop(reader.depth_);
        return 0;
    }
    return __builtin_bit_cast(int, Bits(reader.cursor_) - Bits(reader.begin_));
}
}  // namespace nfs::lua
