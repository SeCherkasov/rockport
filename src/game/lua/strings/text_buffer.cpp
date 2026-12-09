#include "game/lua/strings/interned_string.h"
#include "game/lua/values/scalar_text_conversion.h"
#include "game/lua/strings/text_buffer.h"
#include "game/lua/strings/value_concatenation.h"

#include <bit>
#include "core/hook.h"

namespace nfs::lua {

namespace {
// Only the allocation-facing string prefix is known by this owner.
struct __attribute__((may_alias)) StringPrefix {
    unsigned char unk_00[0xc];
    unsigned length;
    char text[1];
};
static_assert(offsetof(StringPrefix, length) == 0xc);
static_assert(offsetof(StringPrefix, text) == 0x10);

unsigned Address(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
template<class T> T* Pointer(unsigned address) { return reinterpret_cast<T*>(address); }
int Signed(unsigned bits) { return std::bit_cast<int>(bits); }
volatile TextBuffer& Fields(TextBuffer* self) { return *self; }
volatile ValueStack& Stack(ValueStack* state) { return *state; }
volatile Value& Slot(Value* value) { return *value; }
unsigned Used(TextBuffer* self) { return Address(Fields(self).cursor) - Address(self) - 0xcu; }
char* Storage(TextBuffer* self) { return Pointer<char>(Address(self) + 0xcu); }
Value* TopValue(ValueStack* state) { return Pointer<Value>(Address(Stack(state).top) - 8u); }

bool MakeString(ValueStack* state, Value* value) {
    if (value == nullptr) return false;
    return Slot(value).kind == 4 || ScalarTextConversion::ConvertNumber(state, value) != 0;
}
unsigned StringLength(ValueStack* state, Value* value) {
    if (!MakeString(state, value)) return 0;
    auto* string = Pointer<StringPrefix>(Slot(value).payload);
    return static_cast<volatile StringPrefix*>(string)->length;
}
const char* StringText(ValueStack* state, Value* value) {
    if (!MakeString(state, value)) return nullptr;
    return Pointer<char>(Slot(value).payload + 0x10u);
}
}

int TextBuffer::FlushEntry() {
    asm volatile("push %%esi\n\tcall %P0\n\tlea 4(%%esp),%%esp\n\tret"
                 :: "i"(&TextBuffer::Flush));
}
int TextBuffer::Flush(TextBuffer* self) {
    const unsigned length = Used(self);
    if (length == 0) return 0;
    Publish(self, length);
    return 1;
}

// Both publication kernels hold the original state and top across allocation.
// The three allocator words must precede the tag store. The second kernel
// leaves those words pending until the measured coalescing call has returned.
void TextBuffer::Publish(TextBuffer*, unsigned) {
    asm volatile(
        "push %%ebx\n\tpush %%ebp\n\tpush %%esi\n\tpush %%edi\n\t"
        "mov 20(%%esp),%%esi\n\tmov 24(%%esp),%%eax\n\t"
        "mov 8(%%esi),%%edi\n\tmov 8(%%edi),%%ebx\n\tlea 12(%%esi),%%ebp\n\t"
        "push %%eax\n\tpush %%ebp\n\tpush %%edi\n\tmovl $4,(%%ebx)\n\tcall %P0\n\t"
        "mov %%eax,4(%%ebx)\n\tmov 8(%%edi),%%ecx\n\tadd $12,%%esp\n\t"
        "add $8,%%ecx\n\tmov %%ecx,8(%%edi)\n\tmov 4(%%esi),%%eax\n\t"
        "mov %%ebp,(%%esi)\n\tinc %%eax\n\tmov %%eax,4(%%esi)\n\t"
        "pop %%edi\n\tpop %%esi\n\tpop %%ebp\n\tpop %%ebx\n\tret"
        :: "i"(&InternedString::Intern));
}
void TextBuffer::PublishAndCoalesce(TextBuffer*, unsigned) {
    asm volatile(
        "push %%ebx\n\tpush %%ebp\n\tpush %%esi\n\tpush %%edi\n\t"
        "mov 20(%%esp),%%esi\n\tmov 24(%%esp),%%eax\n\t"
        "mov 8(%%esi),%%edi\n\tmov 8(%%edi),%%ebx\n\tlea 12(%%esi),%%ebp\n\t"
        "push %%eax\n\tpush %%ebp\n\tpush %%edi\n\tmovl $4,(%%ebx)\n\tcall %P0\n\t"
        "mov %%eax,4(%%ebx)\n\taddl $8,8(%%edi)\n\tmov 4(%%esi),%%edx\n\tinc %%edx\n\t"
        "push %%esi\n\tmov %%ebp,(%%esi)\n\tmov %%edx,4(%%esi)\n\tcall %P1\n\t"
        "add $16,%%esp\n\tpop %%edi\n\tpop %%esi\n\tpop %%ebp\n\tpop %%ebx\n\tret"
        :: "i"(&InternedString::Intern), "i"(&TextBuffer::Coalesce));
}

void TextBuffer::Coalesce(TextBuffer*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret" :: "i"(&TextBuffer::CoalesceArgument));
}
void TextBuffer::CoalesceArgument(volatile unsigned* bufferCell) {
    TextBuffer* selected = Pointer<TextBuffer>(*bufferCell);
    if (Signed(Fields(selected).pieceCount) <= 1) return;
    ValueStack* const state = Fields(selected).state;
    unsigned total = StringLength(state, TopValue(state));
    unsigned offset = 0xfffffff0u;
    unsigned guard = 0xffffd8f1u;  // Native -9999, not the old -0x2710f typo.
    unsigned bias = 0xfffec788u;
    unsigned taken = 1;
    for (;;) {
        Value* value;
        if (Signed(bias) < -0x13888) {
            value = Pointer<Value>(Address(Stack(state).base) + offset - 8u);
            if (Address(value) >= Address(Stack(state).top)) value = nullptr;
        } else if (Signed(bias) < -8) {
            value = Pointer<Value>(Address(Stack(state).top) + offset);
        } else if (bias == 0) {
            value = Pointer<Value>(Address(state) + 0x40u);
        } else if (bias == 0xfffffff8u) {
            value = Pointer<Value>(Address(Stack(state).shared) + 0x2cu);
        } else {
            Value* const last = Pointer<Value>(Address(Stack(state).base) - 8u);
            const unsigned payload = Slot(last).payload;
            const unsigned limit = *Pointer<volatile unsigned char>(payload + 7u);
            value = Signed(guard) > static_cast<int>(limit)
                ? nullptr : Pointer<Value>(payload + bias + 8u);
        }
        const unsigned length = StringLength(state, value);
        selected = Pointer<TextBuffer>(*bufferCell);
        const unsigned count = Fields(selected).pieceCount;
        if (Signed(count - taken + 1u) < 10 && total <= length) break;
        total += length;
        offset -= 8u;
        ++taken;
        bias += 8u;
        ++guard;
        if (Signed(taken) >= Signed(count)) {
            selected = Pointer<TextBuffer>(*bufferCell);
            break;
        }
    }
    ValueConcatenation::Top(state, Signed(taken));
    Fields(selected).pieceCount = Fields(selected).pieceCount + 1u - taken;
}

char* TextBuffer::Prepare(TextBuffer* self) {
    // Keep the native held self separate from the caller's writable cell.
    TextBuffer* volatile heldSelf = self;
    TextBuffer* const buffer = heldSelf;
    const unsigned length = Used(buffer);
    if (length != 0) PublishAndCoalesce(buffer, length);
    return Storage(heldSelf);
}
void TextBuffer::Append(TextBuffer*, const char*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret" :: "i"(&TextBuffer::AppendArguments));
}
void TextBuffer::AppendArguments(volatile unsigned* arguments) {
    unsigned remaining = arguments[2];
    if (remaining == 0) return;
    TextBuffer* const self = Pointer<TextBuffer>(arguments[0]);
    arguments[2] = remaining;
    do {
        const unsigned cursor = Address(Fields(self).cursor);
        if (cursor >= Address(self) + 0x20cu) {
            const unsigned length = cursor - Address(self) - 0xcu;
            if (length != 0) PublishAndCoalesce(self, length);
        }
        const unsigned text = arguments[1];
        const unsigned char byte = *Pointer<volatile unsigned char>(text);
        char* const destination = Fields(self).cursor;
        *static_cast<volatile char*>(destination) = static_cast<char>(byte);
        const unsigned nextCursor = Address(Fields(self).cursor) + 1u;
        arguments[1] = text + 1u;
        remaining = arguments[2] - 1u;
        Fields(self).cursor = Pointer<char>(nextCursor);
        arguments[2] = remaining;
    } while (remaining != 0);
}
void TextBuffer::AppendText(TextBuffer*, const char*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret" :: "i"(&TextBuffer::AppendTextArguments));
}
void TextBuffer::AppendTextArguments(volatile unsigned* arguments) {
    const char* const text = Pointer<char>(arguments[1]);
    unsigned length = 0;
    while (*Pointer<volatile unsigned char>(Address(text) + length) != 0) ++length;
    TextBuffer* const self = Pointer<TextBuffer>(arguments[0]);
    Append(self, text, length);
}
void TextBuffer::Finish(TextBuffer* self) {
    const unsigned length = Used(self);
    if (length != 0) Publish(self, length);
    const unsigned count = Fields(self).pieceCount;
    ValueStack* const state = Fields(self).state;
    ValueConcatenation::Top(state, Signed(count));
    Fields(self).pieceCount = 1;
}

void TextBuffer::CountAndCoalesce(TextBuffer*) {
    asm volatile("mov 4(%%esp),%%eax\n\tmov 4(%%eax),%%edx\n\tinc %%edx\n\t"
                 "push %%eax\n\tmov %%edx,4(%%eax)\n\tcall %P0\n\t"
                 "add $4,%%esp\n\tret" :: "i"(&TextBuffer::Coalesce));
}
void TextBuffer::AppendTop(TextBuffer*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret" :: "i"(&TextBuffer::AppendTopArgument));
}
void TextBuffer::CopyTopAndPop(volatile unsigned*, TextBuffer*, const char*, unsigned,
                              ValueStack*) {
    // Native reloads the actual incoming buffer between the dword and byte
    // portions of the copy, before publishing the cursor and popping the value.
    asm volatile(
        "push %%ebx\n\tpush %%ebp\n\tpush %%esi\n\tpush %%edi\n\t"
        "mov 24(%%esp),%%eax\n\tmov (%%eax),%%edi\n\tmov 28(%%esp),%%esi\n\t"
        "mov 32(%%esp),%%ebp\n\tmov 36(%%esp),%%ebx\n\tmov %%ebp,%%eax\n\t"
        "mov %%eax,%%ecx\n\tshr $2,%%ecx\n\trep movsl\n\tmov %%eax,%%ecx\n\t"
        "mov 20(%%esp),%%eax\n\tmov (%%eax),%%eax\n\tand $3,%%ecx\n\trep movsb\n\t"
        "add %%ebp,(%%eax)\n\tmov 8(%%ebx),%%eax\n\tsub $8,%%eax\n\tmov %%eax,8(%%ebx)\n\t"
        "pop %%edi\n\tpop %%esi\n\tpop %%ebp\n\tpop %%ebx\n\tret" ::: "memory");
}
void TextBuffer::AppendTopArgument(volatile unsigned* bufferCell) {
    TextBuffer* const self = Pointer<TextBuffer>(*bufferCell);
    ValueStack* const state = Fields(self).state;
    const unsigned length = StringLength(state, TopValue(state));
    const unsigned room = Address(self) - Address(Fields(self).cursor) + 0x20cu;
    if (length <= room) {
        const char* const text = StringText(state, TopValue(state));
        CopyTopAndPop(bufferCell, self, text, length, state);
        return;
    }
    if (Flush(self) != 0) {
        unsigned where = Address(Stack(state).top);
        Value* const below = Pointer<Value>(where - 16u);
        while (where > Address(below)) {
            Value* const source = Pointer<Value>(where - 8u);
            Value* const destination = Pointer<Value>(where);
            Slot(destination).kind = Slot(source).kind;
            Slot(destination).payload = Slot(source).payload;
            where -= 8u;
        }
        Value* const freshTop = Stack(state).top;
        Slot(below).kind = Slot(freshTop).kind;
        Slot(below).payload = Slot(freshTop).payload;
    }
    CountAndCoalesce(self);
}

}  // namespace nfs::lua

NFS_BIND_CODE(0x006161a0, nfs::lua::TextBuffer::FlushEntry);
NFS_DIAGNOSTIC_CODE(0x006161a0, nfs::lua::TextBuffer::FlushEntry);
NFS_BIND_CODE(0x006161f0, nfs::lua::TextBuffer::Coalesce);
NFS_DIAGNOSTIC_CODE(0x006161f0, nfs::lua::TextBuffer::Coalesce);
NFS_BIND_CODE(0x00616360, nfs::lua::TextBuffer::Prepare);
NFS_DIAGNOSTIC_CODE(0x00616360, nfs::lua::TextBuffer::Prepare);
NFS_BIND_CODE(0x006163b0, nfs::lua::TextBuffer::Append);
NFS_DIAGNOSTIC_CODE(0x006163b0, nfs::lua::TextBuffer::Append);
NFS_BIND_CODE(0x00616430, nfs::lua::TextBuffer::AppendText);
NFS_DIAGNOSTIC_CODE(0x00616430, nfs::lua::TextBuffer::AppendText);
NFS_BIND_CODE(0x00616460, nfs::lua::TextBuffer::Finish);
NFS_DIAGNOSTIC_CODE(0x00616460, nfs::lua::TextBuffer::Finish);
NFS_BIND_CODE(0x006164c0, nfs::lua::TextBuffer::AppendTop);
NFS_DIAGNOSTIC_CODE(0x006164c0, nfs::lua::TextBuffer::AppendTop);
