#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/class_008a2c68.h"
#include "game/frontend/legacy/class_008a2ca8.h"
#include "game/frontend/legacy/class_008a2cd8.h"
#include "game/frontend/legacy/fengine.h"
#include "game/frontend/original_data/objects.h"

// One run of small self-contained functions from 0x005AFA10 to 0x005B1F80.
//
// Nothing here calls out of itself: every body in this file is arithmetic over
// its arguments, over the object in ecx, or over one flat list, so the whole
// file crosses the boundary with the original exactly nowhere -- there is not
// one OriginalAt in it. Three families make up most of it. The first is the
// narrow/wide text pair the configuration reader uses (0x005AFAD0..0x005AFE00):
// decimal in and out, case-folded comparison of a byte string against a
// sixteen-bit one, and the escape decoder that turns one line of a file into a
// wide string. The second is a small input-state record with a current flag
// word at +0x0E and the previous one at +0x0C, and the four predicates that ask
// what changed between them (0x005B0280..0x005B0390). The third is a plain
// linear-scan family: count at one offset, array at the next, a fixed stride,
// compare the first word of each element -- the same shape at five addresses
// with five different strides, which is why they are written out one by one
// rather than as a template: the answers differ in kind, some give an index,
// some a pointer, some zero and some -1 for "not found".
//
// Four bodies transcribe loops that GCC knows by name: 0x005B0E80 is a memset,
// 0x005B0EC0 a strcpy, 0x005B0EE0 a strlen, and 0x005B16F0 spells a strlen out
// inline. At -O3 the first of them does become a call to memset -- the only
// undefined symbol this file has besides the hook registration -- so it wants
// the treatment string.cpp already gets:
//
//     set_source_files_properties(<this file> PROPERTIES COMPILE_OPTIONS
//                                 -fno-builtin)
//
// With that flag the object references nothing outside the module at all.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The fold the text family applies before comparing: lower-case ASCII moves up
// by thirty-two and everything else is left alone. The original spells it as
// `add cl,0xe0` guarded by a signed pair of byte compares, so bytes above 0x7F
// are negative there and fall outside the range on the first test.
char FoldUpper(char value) {
    if (value >= 'a' && value <= 'z') {
        return static_cast<char>(value - 32);
    }
    return value;
}

}  // namespace

// Zeroes six words and puts -1 in the seventh; the object comes back in eax.
void* NFS_THISCALL Construct_5afa60(void* self) {
    At<unsigned>(self, 0x0) = 0;
    At<unsigned>(self, 0x4) = 0;
    At<unsigned>(self, 0x8) = 0;
    At<unsigned>(self, 0xc) = 0;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned>(self, 0x14) = 0xffffffffu;
    At<unsigned>(self, 0x18) = 0;
    return self;
}

// Takes a pair and clears the third slot. The first argument is still in eax at
// the ret, so it is given back rather than dropped.
unsigned NFS_THISCALL StoreTwo_5afab0(void* self, unsigned first,
                                      unsigned second) {
    At<unsigned>(self, 0x0) = first;
    At<unsigned>(self, 0x4) = second;
    At<unsigned>(self, 0x8) = 0;
    return first;
}

// One ASCII digit or not. The compares are signed, so a byte above 0x7F is
// below '0' and answers no.
int IsAsciiDigit_5afad0(char value) {
    if (value < '0') {
        return 0;
    }
    if (value > '9') {
        return 0;
    }
    return 1;
}

// Decimal in: digits are taken while they last, the first non-digit ends it,
// and there is no sign and no overflow check. A null pointer answers zero.
int ParseDecimal_5afaf0(const char* text) {
    if (text == nullptr) {
        return 0;
    }
    int value = 0;
    char c = *text;
    while (c != 0) {
        if (c < '0' || c > '9') {
            break;
        }
        value = value * 10 + (c - '0');
        ++text;
        c = *text;
    }
    return value;
}

// Decimal out, most significant digit first, and the answer is the address of
// the terminator it wrote -- the one caller appends a backslash there. The
// scale is found by multiplying up past the value and then dividing back once,
// so a zero value leaves a scale of zero and writes nothing but the
// terminator. The value arrives in eax and the buffer in ecx; edx is untouched
// and is named only to reach the third register.
char* NFS_REGPARM3 FormatDecimal_5afb20(unsigned value, unsigned /*unused_edx*/,
                                        char* out) {
    unsigned scale = 1;
    if (value >= scale) {
        do {
            scale *= 10;
        } while (scale <= value);
    }
    scale /= 10;
    while (scale != 0) {
        const unsigned digit = value / scale;
        *out = static_cast<char>('0' + digit);
        value -= digit * scale;
        scale /= 10;
        ++out;
    }
    *out = '\0';
    return out;
}

// Linear scan of a table of 0x1C-byte records whose key sits at +0x14 of each,
// with the count at +0x18 and the base at +0x24. Answers the index or -1.
int NFS_THISCALL IndexOf_5afb90(void* self, unsigned key) {
    const unsigned count = At<unsigned>(self, 0x18);
    if (count == 0) {
        return -1;
    }
    const unsigned char* entry = At<unsigned char*>(self, 0x24) + 0x14;
    unsigned index = 0;
    do {
        if (*reinterpret_cast<const unsigned*>(entry) == key) {
            return static_cast<int>(index);
        }
        ++index;
        entry += 0x1c;
    } while (index < count);
    return -1;
}

// Case-folded comparison of a byte string against a sixteen-bit one, run to the
// end of the byte string. A wide unit outside the range the fold understands
// ends it at once, and the difference is then taken over the raw units, not the
// folded ones -- so the answer on that path is signed-byte minus signed-word.
// Inside the range only the low byte of the wide unit takes part.
int NFS_REGPARM3 CompareFolded_5afc80(const char* narrow,
                                      unsigned /*unused_edx*/,
                                      const short* wide) {
    for (;;) {
        const short unit = *wide;
        if (unit < -128 || unit >= 127) {
            return static_cast<int>(*narrow) - static_cast<int>(unit);
        }
        const char raw = *narrow;
        const int left = FoldUpper(raw);
        const int right = FoldUpper(static_cast<char>(unit & 0xff));
        const int difference = left - right;
        if (difference != 0) {
            return difference;
        }
        ++wide;
        if (unit == 0) {
            return 0;
        }
        ++narrow;
        if (raw == 0) {
            return 0;
        }
    }
}

// The same comparison with the end-of-string test moved in front of the fold:
// a byte string that has run out is equal to whatever is left of the wide one,
// on the out-of-range path as well.
int NFS_REGPARM3 CompareFolded_5afcf0(const char* narrow,
                                      unsigned /*unused_edx*/,
                                      const short* wide) {
    for (;;) {
        const short unit = *wide;
        if (unit < -128 || unit >= 127) {
            const char tail = *narrow;
            if (tail == 0) {
                return 0;
            }
            return static_cast<int>(tail) - static_cast<int>(unit);
        }
        const char raw = *narrow;
        if (raw == 0) {
            return 0;
        }
        const int left = FoldUpper(raw);
        const int right = FoldUpper(static_cast<char>(unit & 0xff));
        const int difference = left - right;
        if (difference != 0) {
            return difference;
        }
        ++wide;
        if (unit == 0) {
            return 0;
        }
        ++narrow;
    }
}

// Narrows a sixteen-bit string into a byte one, refusing the whole thing the
// moment a unit will not fit. The refusal leaves the bytes written so far in
// place and no terminator behind them -- the original does not undo them.
bool NFS_FASTCALL NarrowCopy_5afd60(const short* source, char* destination) {
    if (source == nullptr) {
        return false;
    }
    if (destination == nullptr) {
        return false;
    }
    short unit = *source;
    while (unit != 0) {
        if (unit < -128) {
            return false;
        }
        if (unit > 127) {
            return false;
        }
        *destination = static_cast<char>(unit & 0xff);
        ++source;
        unit = *source;
        ++destination;
    }
    *destination = '\0';
    return true;
}

// One line of a byte file into a wide string, with two escapes: `\\` stands for
// one backslash, and a backslash followed by anything else opens a decimal
// escape that runs until the next backslash and puts that number in as a single
// wide unit. CR and LF end the line, and the run of them after it is stepped
// over before the position is written back. The answer is one when there is
// still text left after that.
//
// The accumulator is sixteen bits on purpose. The original keeps it in edi and
// widens each digit with `movsx ax,al`, which leaves the top half of eax at
// whatever the previous branch put there and adds that junk into edi above bit
// fifteen; only DI is ever stored, and multiplying by ten never carries
// downwards, so the low half is clean and the junk cannot reach it.
int NFS_STDCALL ReadEscapedLine_5afe00(short* out, const char* text,
                                       unsigned* position, unsigned limit) {
    unsigned index = *position;
    short* cursor = out;
    if (index < limit) {
        bool escaping = false;
        unsigned short code = 0;
        const char* source = text + index;
        for (;;) {
            const char c = *source;
            if (c == '\r' || c == '\n') {
                break;
            }
            if (escaping) {
                if (c == '\\') {
                    *cursor = static_cast<short>(code);
                    ++cursor;
                    escaping = false;
                } else if (c >= '0' && c <= '9') {
                    code = static_cast<unsigned short>(code * 10 + (c - '0'));
                }
            } else if (c == '\\') {
                if (index + 1 < limit && text[index + 1] == '\\') {
                    *cursor = '\\';
                    ++cursor;
                } else {
                    escaping = true;
                    code = 0;
                }
            } else {
                *cursor = static_cast<short>(c);
                ++cursor;
            }
            ++index;
            ++source;
            if (index >= limit) {
                break;
            }
        }
    }
    *cursor = 0;
    while (index < limit) {
        const char c = text[index];
        if (c != '\r' && c != '\n') {
            break;
        }
        ++index;
    }
    *position = index;
    return index < limit ? 1 : 0;
}

// A four-by-four identity, written row by row. eax holds the zero the whole way
// through and one of the two callers returns straight through it, so the zero
// is given back instead of being left to the code generator.
unsigned NFS_THISCALL LoadIdentity_5b0040(void* self) {
    At<unsigned>(self, 0x00) = 0x3f800000u;
    At<unsigned>(self, 0x04) = 0;
    At<unsigned>(self, 0x08) = 0;
    At<unsigned>(self, 0x0c) = 0;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned>(self, 0x14) = 0x3f800000u;
    At<unsigned>(self, 0x18) = 0;
    At<unsigned>(self, 0x1c) = 0;
    At<unsigned>(self, 0x20) = 0;
    At<unsigned>(self, 0x24) = 0;
    At<unsigned>(self, 0x28) = 0x3f800000u;
    At<unsigned>(self, 0x2c) = 0;
    At<unsigned>(self, 0x30) = 0;
    At<unsigned>(self, 0x34) = 0;
    At<unsigned>(self, 0x38) = 0;
    At<unsigned>(self, 0x3c) = 0x3f800000u;
    return 0;
}

// The same scan as IndexOf_5afb90 over a different table: count at +0x10, base
// at +0x14, twelve-byte records keyed on their first word.
int NFS_THISCALL IndexOf_5b0110(void* self, unsigned key) {
    const unsigned count = At<unsigned>(self, 0x10);
    if (count == 0) {
        return -1;
    }
    const unsigned char* entry = At<unsigned char*>(self, 0x14);
    unsigned index = 0;
    do {
        if (*reinterpret_cast<const unsigned*>(entry) == key) {
            return static_cast<int>(index);
        }
        ++index;
        entry += 0xc;
    } while (index < count);
    return -1;
}

// Empties the input-state record: three axes at +0x00/+0x04/+0x08, the previous
// and current flag words at +0x0C/+0x0E, three counters at +0x10/+0x14/+0x18
// and two bytes at +0x1C/+0x1D.
void NFS_THISCALL Construct_5b01b0(void* self) {
    At<unsigned>(self, 0x8) = 0;
    At<unsigned>(self, 0x4) = 0;
    At<unsigned>(self, 0x0) = 0;
    At<unsigned short>(self, 0xe) = 0;
    At<unsigned short>(self, 0xc) = 0;
    At<unsigned>(self, 0x18) = 0;
    At<unsigned>(self, 0x14) = 0;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned char>(self, 0x1c) = 0;
    At<unsigned char>(self, 0x1d) = 0;
}

// Every bit of the mask set now and not all of them set before. The compares
// are sixteen bits wide on both sides, so anything above bit fifteen of the
// argument takes no part.
int NFS_THISCALL MaskOnNowOffBefore_5b0280(void* self, unsigned mask) {
    const unsigned short wanted = static_cast<unsigned short>(mask);
    const unsigned short now =
        static_cast<unsigned short>(At<unsigned short>(self, 0xe) & mask);
    if (now != wanted) {
        return 0;
    }
    const unsigned short before =
        static_cast<unsigned short>(At<unsigned short>(self, 0xc) & mask);
    if (before == wanted) {
        return 0;
    }
    return 1;
}

// Every bit of the mask set now and set before as well.
int NFS_THISCALL MaskOnNowAndBefore_5b02b0(void* self, unsigned mask) {
    const unsigned short wanted = static_cast<unsigned short>(mask);
    const unsigned short now =
        static_cast<unsigned short>(At<unsigned short>(self, 0xe) & mask);
    if (now != wanted) {
        return 0;
    }
    const unsigned short before =
        static_cast<unsigned short>(At<unsigned short>(self, 0xc) & mask);
    if (before != wanted) {
        return 0;
    }
    return 1;
}

// Every bit of the mask set now, with nothing asked about before. The original
// spells the equality out with neg/sbb/inc and returns it in al alone.
bool NFS_THISCALL MaskOnNow_5b02e0(void* self, unsigned mask) {
    const unsigned short wanted = static_cast<unsigned short>(mask);
    const unsigned short now =
        static_cast<unsigned short>(At<unsigned short>(self, 0xe) & mask);
    return now == wanted;
}

// The smallest of the counters the mask selects, or 0xFFFFFFFF when it selects
// none. The counters start at +0x10 and run one per bit; the original unrolls
// the walk four bits at a time and covers all thirty-two, but the mask arrives
// as a sixteen-bit word, so the upper half never selects anything and the array
// is never read past its sixteenth entry.
unsigned NFS_THISCALL MinSelected_5b0300(void* self, unsigned mask) {
    const unsigned bits = mask & 0xffffu;
    const unsigned* values = &At<unsigned>(self, 0x10);
    unsigned best = 0xffffffffu;
    for (unsigned i = 0; i < 32; ++i) {
        if ((bits & (1u << i)) != 0 && best >= values[i]) {
            best = values[i];
        }
    }
    return best;
}

// Every bit of the mask clear now and set before.
int NFS_THISCALL MaskOffNowOnBefore_5b0390(void* self, unsigned mask) {
    const unsigned short wanted = static_cast<unsigned short>(mask);
    const unsigned short now =
        static_cast<unsigned short>(At<unsigned short>(self, 0xe) & mask);
    if (now == wanted) {
        return 0;
    }
    const unsigned short before =
        static_cast<unsigned short>(At<unsigned short>(self, 0xc) & mask);
    if (before != wanted) {
        return 0;
    }
    return 1;
}

// Takes the amount off each of the three counters the mask selects, stopping at
// zero rather than wrapping. The comparison is unsigned, so a counter equal to
// the amount lands on the zero branch, not on the subtraction.
void NFS_THISCALL SubtractSelected_5b03c0(void* self, unsigned mask,
                                          unsigned amount) {
    const unsigned bits = mask & 0xffffu;
    unsigned* values = &At<unsigned>(self, 0x10);
    for (unsigned i = 0; i < 3; ++i) {
        if ((bits & (1u << i)) != 0) {
            if (values[i] > amount) {
                values[i] -= amount;
            } else {
                values[i] = 0;
            }
        }
    }
}

// Names the class and clears four words; the object comes back in eax.
void* NFS_THISCALL Construct_5b0420(void* self) {
    auto* const obj = static_cast<Class_008A2C68*>(self);
    obj->field_0 = NFS_AT(rdata_008A2C68);
    At<unsigned>(self, 0x4) = 0;
    At<unsigned>(self, 0x8) = 0;
    obj->field_c = 0;
    obj->field_10 = 0;
    return self;
}

// Linear scan over sixteen-byte records -- count at +0x6C, base at +0x70, key
// in the first word -- answering the record itself, or null.
void* NFS_THISCALL FindEntry_5b0530(void* self, unsigned key) {
    const unsigned count = At<unsigned>(self, 0x6c);
    if (count == 0) {
        return nullptr;
    }
    unsigned char* const base = At<unsigned char*>(self, 0x70);
    unsigned char* entry = base;
    unsigned index = 0;
    do {
        if (*reinterpret_cast<const unsigned*>(entry) == key) {
            return base + index * 0x10u;
        }
        ++index;
        entry += 0x10;
    } while (index < count);
    return nullptr;
}

// Hands out the next value of a global counter and steps it on.
unsigned NextCounter_5b0730() {
    const unsigned value = NFS_OBJ(data_008F56C4);
    NFS_OBJ(data_008F56C4) = value + 1;
    return value;
}

// One entry of a sixteen-bit array that starts at +0x04. Only ax is written, so
// what a caller sees above bit fifteen in the original is the top half of the
// index it passed in; nothing reads it.
unsigned short NFS_THISCALL WordAt_5b0790(void* self, unsigned index) {
    return *reinterpret_cast<unsigned short*>(
        static_cast<unsigned char*>(self) + 0x4 + index * 2u);
}

// The end of a variable-length record: a four-byte head with the payload length
// in its second word, and the payload behind it.
void* NFS_THISCALL EndOfRecord_5b07b0(void* self) {
    return static_cast<unsigned char*>(self) + 0x4 + At<unsigned short>(self, 0x2);
}



// Writes a byte at +0x28 of the object it is handed, or does nothing when the
// pointer is null. Nothing arrives in ecx: both arguments are on the stack.
void NFS_THISCALL StoreByte_5b07f0(void* /*self*/, void* target, unsigned char value) {
    if (target != nullptr) {
        At<unsigned char>(target, 0x28) = value;
    }
}


// The same list at +0x100, searched for one node by identity.
void* NFS_THISCALL FindInChain_5b08d0(void* self, void* target) {
    void* node = At<void*>(self, 0x100);
    while (node != nullptr) {
        if (node == target) {
            return node;
        }
        node = At<void*>(node, 0x4);
    }
    return nullptr;
}

// Slot nine of the table at 0x008A2C68: sets six bits at +0x1C of whatever it is
// handed and always reports success. Nothing is read out of ecx.
bool NFS_THISCALL SetBits_5b0900(void* /*self*/, void* item) {
    At<unsigned>(item, 0x1c) |= 0x03c00000u;
    return true;
}

// First node of the list at +0xE4 whose +0x20 is not null, or null.
void* NFS_THISCALL FirstWithField_5b0be0(void* self) {
    void* node = At<void*>(self, 0xe4);
    while (node != nullptr) {
        if (At<void*>(node, 0x20) != nullptr) {
            return node;
        }
        node = At<void*>(node, 0x8);
    }
    return nullptr;
}

// First node of the list at +0x412C with bit one set at +0x14, or null. The
// links of this list are at +0x08, not +0x04.
void* NFS_THISCALL FirstWithFlag_5b0c10(void* self) {
    void* node = At<void*>(self, 0x412c);
    while (node != nullptr) {
        if ((At<unsigned char>(node, 0x14) & 2) != 0) {
            return node;
        }
        node = At<void*>(node, 0x8);
    }
    return nullptr;
}

// Two lists tallied into one number. The first, at +0xE0, adds one for every
// node whose value at +0x1C is below the threshold. The second, at +0x4128,
// then runs over its own flag byte: bit one adds, bit zero takes away, and a
// running total still at zero that meets either bit is lifted to one instead.
int NFS_THISCALL Tally_5b0c30(void* self, unsigned char threshold) {
    int count = 0;
    void* node = At<void*>(self, 0xe0);
    if (node != nullptr) {
        const int limit = threshold;
        do {
            if (At<int>(node, 0x1c) < limit) {
                ++count;
            }
            node = At<void*>(node, 0x4);
        } while (node != nullptr);
    }
    void* entry = At<void*>(self, 0x4128);
    while (entry != nullptr) {
        if (count == 0 && (At<unsigned char>(entry, 0x14) & 3) != 0) {
            count = 1;
        } else {
            const unsigned flags = At<unsigned>(entry, 0x14);
            if ((flags & 2) != 0) {
                ++count;
            } else if ((flags & 1) != 0) {
                --count;
            }
        }
        entry = At<void*>(entry, 0x4);
    }
    return count;
}

// A thirty-two entry ring of key/value pairs at +0x514C with the write cursor at
// +0x5148. The key is removed from wherever else it stands before the pair goes
// in, so a key is never in the ring twice; the cursor then steps on with a
// signed modulo, which the original writes out as and/jns/dec/or/inc.
void NFS_THISCALL Remember_5b0c90(void* self, void* key, void* value) {
    auto* const fengine = static_cast<FEngine*>(self);
    unsigned char* const base = static_cast<unsigned char*>(self);
    for (int slot = 0; slot < 32; ++slot) {
        void** const held =
            reinterpret_cast<void**>(base + 0x514c + slot * 8);
        if (*held == key) {
            *held = nullptr;
        }
    }
    int cursor = fengine->field_5148;
    *reinterpret_cast<void**>(base + cursor * 8 + 0x514c) = key;
    cursor = fengine->field_5148;
    *reinterpret_cast<void**>(base + cursor * 8 + 0x5150) = value;
    cursor = fengine->field_5148 + 1;
    fengine->field_5148 = cursor % 32;
}

// The other side of that ring: the value stored against a key, or null. A key
// found in slot zero and a key not found at all give the same answer only
// because a cleared slot holds null.
void* NFS_THISCALL Recall_5b0cf0(void* self, void* key) {
    unsigned char* const base = static_cast<unsigned char*>(self);
    for (int slot = 0; slot < 32; ++slot) {
        if (*reinterpret_cast<void**>(base + 0x514c + slot * 8) == key) {
            return *reinterpret_cast<void**>(base + slot * 8 + 0x5150);
        }
    }
    return nullptr;
}

// Takes the top block off a stack of sixteen 0x100-byte blocks that starts at
// +0x4148, the depth being at +0x4144. An empty stack answers null.
void* NFS_THISCALL PopSlot_5b0d20(void* self) {
    unsigned depth = At<unsigned>(self, 0x4144);
    if (depth == 0) {
        return nullptr;
    }
    --depth;
    At<unsigned>(self, 0x4144) = depth;
    return static_cast<unsigned char*>(self) + 0x4148 + depth * 0x100u;
}

// Empties that stack: the first byte of each of the sixteen blocks is cleared
// and the depth goes to zero. Written out rather than looped -- a loop over a
// constant count of stores is exactly what the optimiser turns into a call into
// the CRT, and the stride here keeps it a loop only by accident.
void NFS_THISCALL ClearSlots_5b0d40(void* self) {
    unsigned char* const base = static_cast<unsigned char*>(self) + 0x4148;
    base[0x000] = 0;
    base[0x100] = 0;
    base[0x200] = 0;
    base[0x300] = 0;
    base[0x400] = 0;
    base[0x500] = 0;
    base[0x600] = 0;
    base[0x700] = 0;
    base[0x800] = 0;
    base[0x900] = 0;
    base[0xa00] = 0;
    base[0xb00] = 0;
    base[0xc00] = 0;
    base[0xd00] = 0;
    base[0xe00] = 0;
    base[0xf00] = 0;
    At<unsigned>(self, 0x4144) = 0;
}

// The CRT's memset: the original spreads the byte over a dword and runs
// rep stosd then the remainder as bytes, which reaches the same bytes a plain
// loop does. Only the low byte of the value takes part.
void FillBytes_5b0e80(void* destination, int value, unsigned count) {
    unsigned char* const out = static_cast<unsigned char*>(destination);
    const unsigned char byte = static_cast<unsigned char>(value);
    for (unsigned i = 0; i < count; ++i) {
        out[i] = byte;
    }
}

// The CRT's strcpy, terminator included. The answer is a pointer one past the
// terminator of the source, not of the destination -- the original walks the
// source and reaches the destination through a fixed difference.
char* CopyString_5b0ec0(char* destination, const char* source) {
    const char* cursor = source;
    for (;;) {
        const char c = *cursor;
        destination[cursor - source] = c;
        ++cursor;
        if (c == 0) {
            break;
        }
    }
    return const_cast<char*>(cursor);
}

// The CRT's strlen.
unsigned Length_5b0ee0(const char* text) {
    const char* cursor = text;
    for (;;) {
        const char c = *cursor;
        ++cursor;
        if (c == 0) {
            break;
        }
    }
    return static_cast<unsigned>(cursor - (text + 1));
}

// The CRT's strcmp, except that the answer is only ever -1, 0 or 1: the
// original turns the borrow of the byte compare into exactly that with a pair
// of sbb. The compare is unsigned, so bytes above 0x7F sort above the rest.
int Compare_5b0f00(const char* first, const char* second) {
    for (;;) {
        const unsigned char left = static_cast<unsigned char>(*first);
        const unsigned char right = static_cast<unsigned char>(*second);
        if (left != right) {
            return left < right ? -1 : 1;
        }
        if (left == 0) {
            return 0;
        }
        ++first;
        ++second;
    }
}

// fabsf, done on the coprocessor stack: the value is loaded as a four-byte
// float and the sign bit dropped at register width.
float Absolute_5b0f60(float value) {
    return __builtin_fabsf(value);
}

// Whether an address falls inside a block of 0x20-byte entries: the base is at
// +0x14 and the count at +0x0C as a sixteen-bit word. The upper bound is
// exclusive, the lower inclusive, and both compares are unsigned.
int NFS_THISCALL Contains_5b1030(void* self, unsigned address) {
    const unsigned base = At<unsigned>(self, 0x14);
    if (address < base) {
        return 0;
    }
    const unsigned end = (At<unsigned short>(self, 0xc) << 5) + base;
    if (address >= end) {
        return 0;
    }
    return 1;
}

// Whether the sixteen-bit field at +0x0E holds thirty-two.
bool NFS_THISCALL FieldIs32_5b1070(void* self) {
    return At<unsigned short>(self, 0xe) == 0x20;
}

// Whether two numbers are within a tolerance of each other, written as a pair of
// one-sided tests so that neither side ever takes a difference. All three
// arrive in registers -- value in eax, target in edx, tolerance in ecx -- and
// the compares are signed.
int NFS_REGPARM3 WithinRange_5b1120(int value, int target, int tolerance) {
    if (value + tolerance < target) {
        return 0;
    }
    if (value - tolerance > target) {
        return 0;
    }
    return 1;
}

// Whether two four-component integer points differ by at most one in every
// component. The original tests them in the order 2, 1, 0, 3, and each
// component the same way WithinRange_5b1120 does.
bool CloseEnoughColor(const int* first, const int* second) {
    if (first[2] + 1 < second[2]) {
        return false;
    }
    if (first[2] - 1 > second[2]) {
        return false;
    }
    if (first[1] + 1 < second[1]) {
        return false;
    }
    if (first[1] - 1 > second[1]) {
        return false;
    }
    if (first[0] + 1 < second[0]) {
        return false;
    }
    if (first[0] - 1 > second[0]) {
        return false;
    }
    if (first[3] + 1 < second[3]) {
        return false;
    }
    if (first[3] - 1 > second[3]) {
        return false;
    }
    return true;
}

// Clears the block from +0x10 to +0x40 and puts 1.0f at +0x34; the object comes
// back in eax. The stores are written in the original's order, which is not the
// order of the offsets.
void* NFS_THISCALL Construct_5b13a0(void* self) {
    At<unsigned>(self, 0x18) = 0;
    At<unsigned>(self, 0x14) = 0;
    At<unsigned>(self, 0x10) = 0;
    At<unsigned>(self, 0x24) = 0;
    At<unsigned>(self, 0x20) = 0;
    At<unsigned>(self, 0x1c) = 0;
    At<unsigned>(self, 0x28) = 0;
    At<unsigned>(self, 0x2c) = 0;
    At<unsigned>(self, 0x30) = 0;
    At<unsigned>(self, 0x34) = 0x3f800000u;
    At<unsigned>(self, 0x40) = 0;
    At<unsigned>(self, 0x3c) = 0;
    At<unsigned>(self, 0x38) = 0;
    return self;
}

// A size per kind, out of the jump table at 0x005B1438. Kind zero shares the
// out-of-range answer of zero -- its table entry points at the default arm --
// and anything above ten answers the same way.
unsigned NFS_STDCALL SizeForKind_5b13d0(unsigned kind) {
    switch (kind) {
        case 1: return 0x10;
        case 2: return 0x1c;
        case 3: return 0x28;
        case 4: return 0x38;
        case 5: return 0x44;
        case 6: return 0x4c;
        case 7: return 0x54;
        case 8: return 0x64;
        case 9: return 0x74;
        case 10: return 0x84;
        default: return 0;
    }
}

// Slot two of the table at 0x008A2CA4: a visitor that stops on the first item
// whose +0x10 matches the value it carries at +0x04, parking that item at +0x08.
// False means stop.
bool NFS_THISCALL MatchAt10_5b15c0(void* self, void* item) {
    auto* const obj = static_cast<Class_008A2CA8*>(self);
    if (At<unsigned>(item, 0x10) != obj->field_4) {
        return true;
    }
    obj->field_8 = item;
    return false;
}

// Counts the entries of a list of tables and adds up the room their names need.
// Each node carries a count at +0x10 and twelve-byte entries at +0x14: the tag
// in the first word, the name in the second. Tags 0x200, 0x201, 0x202 and 0x204
// count; 0x203 does not, and neither does anything outside that range. The
// original tests the range twice over, once after singling out 0x2C1 and once
// again on the far side of that test, and 0x2C1 fails the second copy anyway --
// so one test is what both paths come to.
void CountAndMeasure_5b16f0(void* head, int* count, int* length) {
    void* node = head;
    if (node == nullptr) {
        return;
    }
    while (node != nullptr) {
        const unsigned entries = At<unsigned>(node, 0x10);
        for (unsigned index = 0; index < entries; ++index) {
            const unsigned char* const table = At<unsigned char*>(node, 0x14);
            const unsigned tag =
                *reinterpret_cast<const unsigned*>(table + index * 0xcu);
            if (tag >= 0x200 && tag <= 0x204 && tag != 0x203) {
                ++*count;
                const unsigned char* const again = At<unsigned char*>(node, 0x14);
                const char* const name = *reinterpret_cast<char* const*>(
                    again + index * 0xcu + 4);
                const char* cursor = name;
                for (;;) {
                    const char c = *cursor;
                    ++cursor;
                    if (c == 0) {
                        break;
                    }
                }
                const int measured = static_cast<int>(cursor - (name + 1));
                *length += measured + 1;
            }
        }
        node = At<void*>(node, 0x4);
    }
}

// Names the class and takes three words; the object comes back in eax. The
// original loads them in the order 1, 0, 2 and stores the table between them.
void* NFS_THISCALL Construct_5b18b0(void* self, void* first, void* second,
                                    void* third) {
    At<void*>(self, 0x4) = first;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A2CA4, 0x24);
    At<void*>(self, 0x8) = second;
    At<void*>(self, 0xc) = third;
    return self;
}

// Slot fourteen of the table at 0x008A2CA4: a visitor that counts the items
// carrying one bit at +0x1C and never stops.
bool NFS_THISCALL CountIfFlagged_5b1ad0(void* self, void* item) {
    auto* const obj = static_cast<Class_008A2CD8*>(self);
    if ((At<unsigned>(item, 0x1c) & 0x20000u) != 0) {
        ++obj->field_4;
    }
    return true;
}

// Linear scan over sixteen-byte records -- count at +0xB0, base at +0xAC, key in
// the first word -- answering the record itself, or null. The count is signed
// here, so a negative one finds nothing.
void* NFS_THISCALL FindEntry_5b1df0(void* self, unsigned key) {
    const int count = At<int>(self, 0xb0);
    if (count <= 0) {
        return nullptr;
    }
    unsigned char* const base = At<unsigned char*>(self, 0xac);
    unsigned char* entry = base;
    int index = 0;
    do {
        if (*reinterpret_cast<const unsigned*>(entry) == key) {
            return base + index * 0x10;
        }
        ++index;
        entry += 0x10;
    } while (index < count);
    return nullptr;
}

// Walks the list at +0xA4 for the node whose +0x0C matches, and answers what
// that node keeps at +0x10.
void* NFS_THISCALL LookupValue_5b1e50(void* self, unsigned key) {
    void* node = At<void*>(self, 0xa4);
    while (node != nullptr) {
        if (At<unsigned>(node, 0xc) == key) {
            return At<void*>(node, 0x10);
        }
        node = At<void*>(node, 0x4);
    }
    return nullptr;
}

// The same scan again over twelve-byte records: count at +0x84, base at +0x88,
// unsigned this time.
void* NFS_THISCALL FindEntry_5b1f80(void* self, unsigned key) {
    const unsigned count = At<unsigned>(self, 0x84);
    if (count == 0) {
        return nullptr;
    }
    unsigned char* const base = At<unsigned char*>(self, 0x88);
    unsigned char* entry = base;
    unsigned index = 0;
    do {
        if (*reinterpret_cast<const unsigned*>(entry) == key) {
            return base + index * 0xcu;
        }
        ++index;
        entry += 0xc;
    } while (index < count);
    return nullptr;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005afa60, nfs::frontend::Construct_5afa60);
NFS_DIAGNOSTIC_CODE(0x005afa60, nfs::frontend::Construct_5afa60);
NFS_BIND_CODE(0x005afab0, nfs::frontend::StoreTwo_5afab0);
NFS_DIAGNOSTIC_CODE(0x005afab0, nfs::frontend::StoreTwo_5afab0);
NFS_BIND_CODE(0x005afad0, nfs::frontend::IsAsciiDigit_5afad0);
NFS_DIAGNOSTIC_CODE(0x005afad0, nfs::frontend::IsAsciiDigit_5afad0);
NFS_BIND_CODE(0x005afaf0, nfs::frontend::ParseDecimal_5afaf0);
NFS_DIAGNOSTIC_CODE(0x005afaf0, nfs::frontend::ParseDecimal_5afaf0);
NFS_BIND_CODE(0x005afb20, nfs::frontend::FormatDecimal_5afb20);
NFS_DIAGNOSTIC_CODE(0x005afb20, nfs::frontend::FormatDecimal_5afb20);
NFS_BIND_CODE(0x005afb90, nfs::frontend::IndexOf_5afb90);
NFS_DIAGNOSTIC_CODE(0x005afb90, nfs::frontend::IndexOf_5afb90);
NFS_BIND_CODE(0x005afc80, nfs::frontend::CompareFolded_5afc80);
NFS_DIAGNOSTIC_CODE(0x005afc80, nfs::frontend::CompareFolded_5afc80);
NFS_BIND_CODE(0x005afcf0, nfs::frontend::CompareFolded_5afcf0);
NFS_DIAGNOSTIC_CODE(0x005afcf0, nfs::frontend::CompareFolded_5afcf0);
NFS_BIND_CODE(0x005afd60, nfs::frontend::NarrowCopy_5afd60);
NFS_DIAGNOSTIC_CODE(0x005afd60, nfs::frontend::NarrowCopy_5afd60);
NFS_BIND_CODE(0x005afe00, nfs::frontend::ReadEscapedLine_5afe00);
NFS_DIAGNOSTIC_CODE(0x005afe00, nfs::frontend::ReadEscapedLine_5afe00);
// src/game/frontend/legacy/movie.cpp reaches this function by address; with the hook in place
// that call site names the code that lives there -- `CodeAt`.
NFS_BIND_CODE(0x005b0040, nfs::frontend::LoadIdentity_5b0040);
NFS_DIAGNOSTIC_CODE(0x005b0040, nfs::frontend::LoadIdentity_5b0040);
NFS_BIND_CODE(0x005b0110, nfs::frontend::IndexOf_5b0110);
NFS_DIAGNOSTIC_CODE(0x005b0110, nfs::frontend::IndexOf_5b0110);
NFS_BIND_CODE(0x005b01b0, nfs::frontend::Construct_5b01b0);
NFS_DIAGNOSTIC_CODE(0x005b01b0, nfs::frontend::Construct_5b01b0);
NFS_BIND_CODE(0x005b0280, nfs::frontend::MaskOnNowOffBefore_5b0280);
NFS_DIAGNOSTIC_CODE(0x005b0280, nfs::frontend::MaskOnNowOffBefore_5b0280);
NFS_BIND_CODE(0x005b02b0, nfs::frontend::MaskOnNowAndBefore_5b02b0);
NFS_DIAGNOSTIC_CODE(0x005b02b0, nfs::frontend::MaskOnNowAndBefore_5b02b0);
NFS_BIND_CODE(0x005b02e0, nfs::frontend::MaskOnNow_5b02e0);
NFS_DIAGNOSTIC_CODE(0x005b02e0, nfs::frontend::MaskOnNow_5b02e0);
NFS_BIND_CODE(0x005b0300, nfs::frontend::MinSelected_5b0300);
NFS_DIAGNOSTIC_CODE(0x005b0300, nfs::frontend::MinSelected_5b0300);
NFS_BIND_CODE(0x005b0390, nfs::frontend::MaskOffNowOnBefore_5b0390);
NFS_DIAGNOSTIC_CODE(0x005b0390, nfs::frontend::MaskOffNowOnBefore_5b0390);
NFS_BIND_CODE(0x005b03c0, nfs::frontend::SubtractSelected_5b03c0);
NFS_DIAGNOSTIC_CODE(0x005b03c0, nfs::frontend::SubtractSelected_5b03c0);
NFS_BIND_CODE(0x005b0420, nfs::frontend::Construct_5b0420);
NFS_DIAGNOSTIC_CODE(0x005b0420, nfs::frontend::Construct_5b0420);
NFS_BIND_CODE(0x005b0530, nfs::frontend::FindEntry_5b0530);
NFS_DIAGNOSTIC_CODE(0x005b0530, nfs::frontend::FindEntry_5b0530);
NFS_BIND_CODE(0x005b0730, nfs::frontend::NextCounter_5b0730);
NFS_DIAGNOSTIC_CODE(0x005b0730, nfs::frontend::NextCounter_5b0730);
NFS_BIND_CODE(0x005b0790, nfs::frontend::WordAt_5b0790);
NFS_DIAGNOSTIC_CODE(0x005b0790, nfs::frontend::WordAt_5b0790);
NFS_BIND_CODE(0x005b07b0, nfs::frontend::EndOfRecord_5b07b0);
NFS_DIAGNOSTIC_CODE(0x005b07b0, nfs::frontend::EndOfRecord_5b07b0);
NFS_BIND_CODE(0x005b07f0, nfs::frontend::StoreByte_5b07f0);
NFS_DIAGNOSTIC_CODE(0x005b07f0, nfs::frontend::StoreByte_5b07f0);
NFS_BIND_CODE(0x005b08d0, nfs::frontend::FindInChain_5b08d0);
NFS_DIAGNOSTIC_CODE(0x005b08d0, nfs::frontend::FindInChain_5b08d0);
NFS_BIND_CODE(0x005b0900, nfs::frontend::SetBits_5b0900);
NFS_DIAGNOSTIC_CODE(0x005b0900, nfs::frontend::SetBits_5b0900);
NFS_BIND_CODE(0x005b0be0, nfs::frontend::FirstWithField_5b0be0);
NFS_DIAGNOSTIC_CODE(0x005b0be0, nfs::frontend::FirstWithField_5b0be0);
NFS_BIND_CODE(0x005b0c10, nfs::frontend::FirstWithFlag_5b0c10);
NFS_DIAGNOSTIC_CODE(0x005b0c10, nfs::frontend::FirstWithFlag_5b0c10);
NFS_BIND_CODE(0x005b0c30, nfs::frontend::Tally_5b0c30);
NFS_DIAGNOSTIC_CODE(0x005b0c30, nfs::frontend::Tally_5b0c30);
NFS_BIND_CODE(0x005b0c90, nfs::frontend::Remember_5b0c90);
NFS_DIAGNOSTIC_CODE(0x005b0c90, nfs::frontend::Remember_5b0c90);
NFS_BIND_CODE(0x005b0cf0, nfs::frontend::Recall_5b0cf0);
NFS_DIAGNOSTIC_CODE(0x005b0cf0, nfs::frontend::Recall_5b0cf0);
// src/game/frontend/screens/screens.cpp reaches this function by address; with the hook in place
// that call site names the code that lives there -- `CodeAt`.
NFS_BIND_CODE(0x005b0d20, nfs::frontend::PopSlot_5b0d20);
NFS_DIAGNOSTIC_CODE(0x005b0d20, nfs::frontend::PopSlot_5b0d20);
NFS_BIND_CODE(0x005b0d40, nfs::frontend::ClearSlots_5b0d40);
NFS_DIAGNOSTIC_CODE(0x005b0d40, nfs::frontend::ClearSlots_5b0d40);
NFS_BIND_CODE(0x005b0e80, nfs::frontend::FillBytes_5b0e80);
NFS_DIAGNOSTIC_CODE(0x005b0e80, nfs::frontend::FillBytes_5b0e80);
NFS_BIND_CODE(0x005b0ec0, nfs::frontend::CopyString_5b0ec0);
NFS_DIAGNOSTIC_CODE(0x005b0ec0, nfs::frontend::CopyString_5b0ec0);
NFS_BIND_CODE(0x005b0ee0, nfs::frontend::Length_5b0ee0);
NFS_DIAGNOSTIC_CODE(0x005b0ee0, nfs::frontend::Length_5b0ee0);
NFS_BIND_CODE(0x005b0f00, nfs::frontend::Compare_5b0f00);
NFS_DIAGNOSTIC_CODE(0x005b0f00, nfs::frontend::Compare_5b0f00);
NFS_BIND_CODE(0x005b0f60, nfs::frontend::Absolute_5b0f60);
NFS_DIAGNOSTIC_CODE(0x005b0f60, nfs::frontend::Absolute_5b0f60);
NFS_BIND_CODE(0x005b1030, nfs::frontend::Contains_5b1030);
NFS_DIAGNOSTIC_CODE(0x005b1030, nfs::frontend::Contains_5b1030);
NFS_BIND_CODE(0x005b1070, nfs::frontend::FieldIs32_5b1070);
NFS_DIAGNOSTIC_CODE(0x005b1070, nfs::frontend::FieldIs32_5b1070);
NFS_BIND_CODE(0x005b1120, nfs::frontend::WithinRange_5b1120);
NFS_DIAGNOSTIC_CODE(0x005b1120, nfs::frontend::WithinRange_5b1120);
NFS_BIND_CODE(0x005b1280, nfs::frontend::CloseEnoughColor);
NFS_DIAGNOSTIC_CODE(0x005b1280, nfs::frontend::CloseEnoughColor);
NFS_BIND_CODE(0x005b13a0, nfs::frontend::Construct_5b13a0);
NFS_DIAGNOSTIC_CODE(0x005b13a0, nfs::frontend::Construct_5b13a0);
NFS_BIND_CODE(0x005b13d0, nfs::frontend::SizeForKind_5b13d0);
NFS_DIAGNOSTIC_CODE(0x005b13d0, nfs::frontend::SizeForKind_5b13d0);
NFS_BIND_CODE(0x005b15c0, nfs::frontend::MatchAt10_5b15c0);
NFS_DIAGNOSTIC_CODE(0x005b15c0, nfs::frontend::MatchAt10_5b15c0);
NFS_BIND_CODE(0x005b16f0, nfs::frontend::CountAndMeasure_5b16f0);
NFS_DIAGNOSTIC_CODE(0x005b16f0, nfs::frontend::CountAndMeasure_5b16f0);
NFS_BIND_CODE(0x005b18b0, nfs::frontend::Construct_5b18b0);
NFS_DIAGNOSTIC_CODE(0x005b18b0, nfs::frontend::Construct_5b18b0);
NFS_BIND_CODE(0x005b1ad0, nfs::frontend::CountIfFlagged_5b1ad0);
NFS_DIAGNOSTIC_CODE(0x005b1ad0, nfs::frontend::CountIfFlagged_5b1ad0);
NFS_BIND_CODE(0x005b1df0, nfs::frontend::FindEntry_5b1df0);
NFS_DIAGNOSTIC_CODE(0x005b1df0, nfs::frontend::FindEntry_5b1df0);
NFS_BIND_CODE(0x005b1e50, nfs::frontend::LookupValue_5b1e50);
NFS_DIAGNOSTIC_CODE(0x005b1e50, nfs::frontend::LookupValue_5b1e50);
NFS_BIND_CODE(0x005b1f80, nfs::frontend::FindEntry_5b1f80);
NFS_DIAGNOSTIC_CODE(0x005b1f80, nfs::frontend::FindEntry_5b1f80);

// Copies `make twins` found: byte for byte the same body at another address,
// with every relative operand still landing inside it. MSVC 7.1 instantiated
// each of these once per translation unit and the linker folded none of them.
NFS_BIND_CODE(0x004010a0, nfs::frontend::Absolute_5b0f60);
NFS_DIAGNOSTIC_CODE(0x004010a0, nfs::frontend::Absolute_5b0f60);
NFS_BIND_CODE(0x004020b0, nfs::frontend::Absolute_5b0f60);
NFS_DIAGNOSTIC_CODE(0x004020b0, nfs::frontend::Absolute_5b0f60);
NFS_BIND_CODE(0x00444db0, nfs::frontend::Absolute_5b0f60);
NFS_DIAGNOSTIC_CODE(0x00444db0, nfs::frontend::Absolute_5b0f60);
NFS_BIND_CODE(0x00401ea0, nfs::frontend::Length_5b0ee0);
NFS_DIAGNOSTIC_CODE(0x00401ea0, nfs::frontend::Length_5b0ee0);
NFS_BIND_CODE(0x0045c7e0, nfs::frontend::IsAsciiDigit_5afad0);
NFS_DIAGNOSTIC_CODE(0x0045c7e0, nfs::frontend::IsAsciiDigit_5afad0);
