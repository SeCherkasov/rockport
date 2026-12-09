#include "game/lua/tables/table_key_lookup.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "game/lua/strings/packed_identifier_codec.h"
#include "game/lua/values/scalar_text_conversion.h"
#include "game/lua/tables/packed_table_writer.h"
#include "game/lua/values/object_access.h"
#include "game/lua/values/object_associations.h"
#include "game/string/string.h"

namespace nfs { unsigned HashString(const char* text); }
namespace nfs::lua {
int NextEntry_614060(void* state, void* table, void* key);
float ValueAtIndex(void* state, int index);

struct __attribute__((may_alias)) PackedTableWriter::Arguments {
    ValueStack* volatile state;
    unsigned char* volatile output;
    union { volatile unsigned policy; volatile unsigned char policyBytes[4]; };
};
struct __attribute__((may_alias)) PackedTableWriter::NumberScratch {
    union {
        volatile unsigned bits;
        volatile unsigned char bytes[4];
        volatile unsigned short halves[2];
    };
    volatile int small;
};
struct __attribute__((may_alias)) PackedTableWriter::TextScratch {
    const char* volatile text;
    volatile unsigned length;
    volatile unsigned char tag;
};
namespace {
unsigned Bits(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
int Signed(unsigned word) { return __builtin_bit_cast(int, word); }
template<class T> T* Offset(T* pointer, unsigned bytes) {
    return reinterpret_cast<T*>(Bits(pointer) + bytes);
}
volatile ValueStack& Stack(ValueStack* state) { return *state; }
volatile Value& Slot(Value* value) { return *value; }
volatile unsigned char& Byte(unsigned char* output, unsigned offset) {
    return *Offset(output, offset);
}
bool TakeKey(unsigned kind) {
    if (kind > 8) return true;
    return kind == 1 || kind == 3 || kind == 4;
}
bool TakeValue(unsigned kind, const volatile unsigned char* policy) {
    if (kind > 8) return true;
    if (kind == 0 || kind == 6 || kind == 8) return false;
    if (kind == 2 || kind == 7) return *policy != 0;
    return true;
}
}  // namespace

PackedTableWriter::PackedTableWriter(ValueStack* state, Arguments* incoming,
        unsigned char* output, bool packKeys)
    : state_(state), incoming_(incoming), output_(output), packKeys_(packKeys), count_(0) {}

int PackedTableWriter::WriteIncoming(Arguments* incoming) {
    static_assert(sizeof(Arguments) == 12);
    static_assert(offsetof(Arguments, policy) == 8);
    const bool packKeys = incoming->policyBytes[0] == 0;
    unsigned char* const output = incoming->output;
    ValueStack* const state = incoming->state;
    PackedTableWriter writer(state, incoming, output, packKeys);
    return writer.WriteTable();
}
int PackedTableWriter::WriteTable() {
    Value* top = Stack(state_).top;
    Value* const table = Offset(top, 0xfffffff8u);
    if (Bits(table) != 0 && Slot(table).kind == 5) {
        Slot(top).kind = 0;
        top = Offset(Stack(state_).top, 8);
        for (;;) {
            Value* const key = Offset(top, 0xfffffff8u);
            Stack(state_).top = top;
            auto* const tableObject = *reinterpret_cast<void* volatile*>(Bits(top) - 12u);
            if (NextEntry_614060(state_, tableObject, key) == 0) break;
            WritePair();
            top = Offset(Stack(state_).top, 0xfffffff8u);
        }
        Stack(state_).top = Offset(Stack(state_).top, 0xfffffff8u);
    }
    const unsigned finalCount = count_;
    const int result = Signed(finalCount + 1u);
    if (output_ != nullptr) Byte(output_, finalCount) = 0;
    return result;
}
void PackedTableWriter::WritePair() {
    Value* const top = Offset(Stack(state_).top, 8);
    Value* const key = Offset(top, 0xfffffff0u);
    Value* const value = Offset(top, 0xfffffff8u);
    Stack(state_).top = top;
    const unsigned keyKind = Bits(key) == 0 ? 0xffffffffu : Slot(key).kind;
    const unsigned valueKind = Bits(value) == 0 ? 0xffffffffu : Slot(value).kind;
    if (!TakeKey(keyKind) || !TakeValue(valueKind, &incoming_->policyBytes[0])) return;
    for (int index = -2; index <= -1; ++index) {
        unsigned kind;
        volatile unsigned char* const tag = BeginItem(index, kind);
        switch (kind) {
        case 1: WriteBoolean(index, tag); break;
        case 2: WriteLightUserData(index); break;
        case 3: WriteNumber(index, tag); break;
        case 4: WriteText(index, tag); break;
        case 5: WriteNested(); break;
        case 7: WriteUserData(index); break;
        default: break;
        }
    }
}
volatile unsigned char* PackedTableWriter::BeginItem(int index, unsigned& kind) {
    Value* const value = Offset(Stack(state_).top, static_cast<unsigned>(index) * 8u);
    const unsigned fullKind = Bits(value) == 0 ? 0xffffffffu : Slot(value).kind;
    kind = fullKind & 15u;
    const unsigned char tag = static_cast<unsigned char>((index == -2 ? 0xc0u : 0x80u) | kind);
    tag_ = tag;
    volatile unsigned char* mark = &tag_;
    if (output_ != nullptr) {
        mark = Offset(output_, count_);
        *mark = tag;
    }
    count_ = count_ + 1u;
    return mark;
}
void PackedTableWriter::WriteBoolean(int index, volatile unsigned char* tag) {
    Value* const value = state_->PseudoIndex(index);
    bool truth = false;
    if (value != nullptr) {
        const unsigned kind = Slot(value).kind;
        truth = kind != 0 && (kind != 1 || Slot(value).payload != 0);
    }
    const unsigned char before = *tag;
    *tag = static_cast<unsigned char>((before & ~0x10u) | (static_cast<unsigned>(truth) << 4));
}

unsigned __attribute__((noipa, optimize("no-omit-frame-pointer")))
PackedTableWriter::InspectNumber(ValueStack* state, int index,
        volatile unsigned char* tag, NumberScratch* number) {
    static_assert(offsetof(NumberScratch, small) == 4);
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    unsigned encoding;
    // Number's two words stay pending for FST32. FTOL then consumes the
    // unrounded ST0, while the exact-byte test reloads the rounded cell.
    asm volatile("push %%edi\n\tpush %%esi\n\tcall %P[number]\n\t"
        "fsts (%%ebx)\n\tadd $8,%%esp\n\tcall %P[truncate]\n\t"
        "movsbl %%al,%%ecx\n\tmov %%ecx,4(%%ebx)\n\tfildl 4(%%ebx)\n\t"
        "flds (%%ebx)\n\tfucompp\n\tfnstsw %%ax\n\ttest $0x44,%%ah\n\t"
        "mov %[tag],%%edx\n\tjp 1f\n\torb $0x20,(%%edx)\n\t1:\n\t"
        "testb $0x20,(%%edx)\n\tsetne %%al\n\tmovzbl %%al,%%eax\n\t"
        "shl $8,%%eax\n\tmovzbl %%cl,%%edx\n\tor %%edx,%%eax"
        : "=a"(encoding)
        : "S"(state), "D"(index), "b"(number), [tag] "m"(tag),
          [number] "i"(&ValueAtIndex), [truncate] "i"(&::nfs::math::TruncateX87ToInt64)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return encoding;
}
void PackedTableWriter::WriteNumber(int index, volatile unsigned char* tag) {
    NumberScratch number;
    const unsigned encoding = InspectNumber(state_, index, tag, &number);
    unsigned char* const output = output_;
    if ((encoding & 0x100u) != 0) {
        if (output != nullptr) Byte(output, count_) = static_cast<unsigned char>(encoding);
        count_ = count_ + 1u;
    } else {
        if (output != nullptr) {
            const unsigned offset = count_;
            const unsigned char second = number.bytes[1];
            const unsigned char first = number.bytes[0];
            Byte(output, offset + 1u) = second;
            const unsigned short high = number.halves[1];
            Byte(output, offset) = first;
            Byte(output, offset + 2u) = static_cast<unsigned char>(high);
            Byte(output, offset + 3u) = static_cast<unsigned char>(high >> 8);
        }
        count_ = count_ + 4u;
    }
}

void __attribute__((noipa, optimize("no-omit-frame-pointer")))
PackedTableWriter::InspectText(ValueStack* state, int index,
        volatile unsigned char* tag, TextScratch* text) {
    static_assert(offsetof(TextScratch, length) == 4);
    static_assert(offsetof(TextScratch, tag) == 8);
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    // Text2 remains under Length1 through the length store and tag read.
    asm volatile("push %%edi\n\tpush %%esi\n\tcall %P[text]\n\t"
        "mov %%eax,(%%ebx)\n\tpush %%eax\n\tcall %P[length]\n\t"
        "mov %%eax,4(%%ebx)\n\tmov %[tag],%%edx\n\tmovb (%%edx),%%al\n\t"
        "movb %%al,8(%%ebx)\n\tadd $12,%%esp"
        :
        : "S"(state), "D"(index), "b"(text), [tag] "m"(tag),
          [text] "i"(&ScalarTextConversion::Text), [length] "i"(&str::Length)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
void PackedTableWriter::WriteText(int index, volatile unsigned char* tag) {
    TextScratch inspected;
    InspectText(state_, index, tag, &inspected);
    const char* const text = inspected.text;
    if ((inspected.tag & 0x40u) != 0 && packKeys_) {
        const int packed = PackedIdentifierCodec::Encode(text, nullptr);
        if (packed > 0 && packed < Signed(inspected.length + 1u) && packed <= 0x80) {
            if (incoming_->output != nullptr) {
                unsigned char* const output = incoming_->output;
                PackedIdentifierCodec::Encode(text, Offset(output, count_));
            }
            const unsigned char before = *tag;
            const unsigned after = count_ + static_cast<unsigned>(packed);
            output_ = incoming_->output;
            *tag = static_cast<unsigned char>(before | 0x20u);
            count_ = after;
            return;
        }
    }
    unsigned char* const output = incoming_->output;
    if (output != nullptr) str::Copy(reinterpret_cast<char*>(Offset(output, count_)), text);
    const unsigned after = count_ + inspected.length + 1u;
    output_ = incoming_->output;
    count_ = after;
}
void* __attribute__((noipa, optimize("no-omit-frame-pointer")))
PackedTableWriter::ReadLightUserData(ValueStack* state, int index,
        const volatile unsigned* count, unsigned* offset) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    void* bytes;
    // Capture the count before removing the pointer call's two arguments.
    asm volatile("push %%edi\n\tpush %%esi\n\tcall %P[pointer]\n\t"
        "mov (%%ebx),%%ecx\n\tmov %[offset],%%edx\n\tmov %%ecx,(%%edx)\n\tadd $8,%%esp"
        : "=a"(bytes)
        : "S"(state), "D"(index), "b"(count), [offset] "m"(offset),
          [pointer] "i"(&ObjectAccess::UserDataPointer)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return bytes;
}
void PackedTableWriter::WriteLightUserData(int index) {
    unsigned offset;
    const auto* bytes = static_cast<const volatile unsigned char*>(
        ReadLightUserData(state_, index, &count_, &offset));
    unsigned char* const output = output_;
    if (output != nullptr) {
        Byte(output, offset) = bytes[0];
        Byte(output, offset + 1u) = bytes[1];
        Byte(output, offset + 2u) = bytes[2];
        Byte(output, offset + 3u) = bytes[3];
    }
    count_ = offset + 4u;
}

void __attribute__((noipa, optimize("no-omit-frame-pointer")))
PackedTableWriter::CopyUserData(ValueStack* state, int index, unsigned size,
        Arguments* incoming, unsigned offset) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    // The pointer call's two words remain pending through the DWORD copy;
    // the native ADD8 precedes the trailing byte copy.
    asm volatile("push %[index]\n\tpush %[state]\n\tcall %P[pointer]\n\t"
        "mov %[incoming],%%edx\n\tmov 4(%%edx),%%ecx\n\tmov %%eax,%%esi\n\t"
        "mov %[offset],%%eax\n\tlea (%%eax,%%ecx),%%edi\n\tmov %%ebx,%%ecx\n\t"
        "mov %%ecx,%%edx\n\tshr $2,%%ecx\n\trep movsl\n\t"
        "mov %%edx,%%ecx\n\tadd $8,%%esp\n\tand $3,%%ecx\n\trep movsb"
        :
        : "b"(size), [state] "m"(state), [index] "m"(index),
          [incoming] "m"(incoming), [offset] "m"(offset),
          [pointer] "i"(&ObjectAccess::UserDataPointer)
        : "eax", "ecx", "edx", "esi", "edi", "cc", "memory", "st", "st(1)",
          "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
Value* __attribute__((noipa, optimize("no-omit-frame-pointer")))
PackedTableWriter::PushMetadata(ValueStack* state, int index, unsigned* hash) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    Value* value;
    asm volatile("push %%edi\n\tpush %%esi\n\tmovl $0,(%%ebx)\n\t"
        "call %P[push]\n\tmov 8(%%esi),%%eax\n\tadd $8,%%esp\n\tsub $8,%%eax"
        : "=a"(value)
        : "S"(state), "D"(index), "b"(hash), [push] "i"(&ObjectAssociations::PushMetatable)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return value;
}
Value* __attribute__((noipa, optimize("no-omit-frame-pointer")))
PackedTableWriter::ResolveMetadata(ValueStack* state, Value* value) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    Value* current;
    // Get2 stays pending through the interleaved pair copy and fresh top read.
    asm volatile("mov 16(%%edi),%%eax\n\tmov 48(%%eax),%%ecx\n\t"
        "push %%esi\n\tpush %%ecx\n\tcall %P[get]\n\t"
        "mov (%%eax),%%edx\n\tmov %%edx,(%%esi)\n\tmov 4(%%eax),%%eax\n\t"
        "mov %%eax,4(%%esi)\n\tmov 8(%%edi),%%eax\n\tadd $8,%%esp\n\tsub $8,%%eax"
        : "=a"(current)
        : "D"(state), "S"(value), [get] "i"(&TableKeyLookup::Lookup)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return current;
}
unsigned PackedTableWriter::MetadataHash(int index) {
    unsigned hash;
    Value* value = PushMetadata(state_, index, &hash);
    if (Bits(value) != 0 && Slot(value).kind == 5) {
        value = ResolveMetadata(state_, value);
        if (Bits(value) != 0) {
            const unsigned kind = Slot(value).kind;
            if (kind == 4 || kind == 3) {
                const char* text = nullptr;
                if (Slot(value).kind == 4 || ScalarTextConversion::ConvertNumber(state_, value) != 0) {
                    text = reinterpret_cast<const char*>(Slot(value).payload + 0x10u);
                }
                hash = nfs::HashString(text);
            }
        }
    }
    Stack(state_).top = Offset(Stack(state_).top, 0xfffffff8u);
    return hash;
}
void PackedTableWriter::WriteUserData(int index) {
    const unsigned size = ObjectAccess::UserDataSize(state_, index);
    if (output_ != nullptr) Byte(output_, count_) = static_cast<unsigned char>(size);
    count_ = count_ + 1u;
    if (output_ != nullptr) {
        CopyUserData(state_, index, size, incoming_, count_);
        output_ = incoming_->output;
    }
    count_ = count_ + size;
    const unsigned hash = MetadataHash(index);
    unsigned char* const output = output_;
    if (output != nullptr) {
        const unsigned offset = count_;
        Byte(output, offset) = static_cast<unsigned char>(hash);
        Byte(output, offset + 1u) = static_cast<unsigned char>(hash >> 8);
        Byte(output, offset + 2u) = static_cast<unsigned char>(hash >> 16);
        Byte(output, offset + 3u) = static_cast<unsigned char>(hash >> 24);
    }
    count_ = count_ + 4u;
}
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
PackedTableWriter::WriteNested() {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    unsigned char* const output = output_ == nullptr ? nullptr : Offset(output_, count_);
    const volatile unsigned* const policy = &incoming_->policy;
    volatile unsigned* const count = &count_;
    // Recursion borrows the late full policy word. The previous count is
    // read while its three outgoing arguments are still pending.
    asm volatile("mov %[policy],%%eax\n\tmov (%%eax),%%edx\n\tpush %%edx\n\t"
        "push %%edi\n\tpush %%esi\n\tcall %P[write]\n\t"
        "mov (%%ebx),%%ecx\n\tadd $12,%%esp\n\tadd %%eax,%%ecx\n\tmov %%ecx,(%%ebx)"
        :
        : "S"(state_), "D"(output), "b"(count), [policy] "m"(policy), [write] "i"(&Write)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
}

}  // namespace nfs::lua
