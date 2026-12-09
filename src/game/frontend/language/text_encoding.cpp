#include "game/frontend/language/text_encoding.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/string/string.h"
#if !defined(__x86_64__)
#include "game/frontend/original_data/objects.h"
#endif

namespace nfs::frontend::language {

struct __attribute__((may_alias)) Utf8DecodeArguments {
    unsigned short* out;
    int limit;
    const char* source;
};
struct __attribute__((may_alias)) TableDecodeArguments {
    unsigned short* out;
    int limit;
    const unsigned char* source;
};
#if defined(__i386__)
static_assert(sizeof(Utf8DecodeArguments) == 12);
static_assert(sizeof(TableDecodeArguments) == 12);
#endif

namespace {

using Unit __attribute__((may_alias)) = unsigned short;
using Word __attribute__((may_alias)) = unsigned;

unsigned short ReadUnit(const unsigned short* source) {
    return *reinterpret_cast<const volatile Unit*>(source);
}

unsigned short TableUnit(void* converter, unsigned offset) {
    return *reinterpret_cast<const volatile Unit*>(
        static_cast<unsigned char*>(converter) + offset);
}

unsigned BypassTable() {
#if defined(__x86_64__)
    return 0;
#else
    return *reinterpret_cast<const volatile Word*>(NFS_AT(bss_0091CF88));
#endif
}

// The raw operation borrows its limit cell through each output store. The
// existing text-input variant instead reserves a terminator within capacity.
template <bool TextInput>
unsigned DecodeTable(void* converter, volatile TableDecodeArguments& arguments) {
    const int initialLimit = arguments.limit;
    bool flawed = false;
    int written = 0;
    if (initialLimit > 0) {
        unsigned short* const out = arguments.out;
        const unsigned char* source = arguments.source;
        for (;;) {
            if constexpr (TextInput) {
                if (written >= initialLimit - 1) {
                    break;
                }
            }
            bool ended = false;
            const unsigned char byte = *static_cast<const volatile unsigned char*>(source++);
            unsigned short unit;
            if (byte < 0x80u || BypassTable() != 0) {
                unit = byte;
            } else {
                const unsigned short lead = TableUnit(converter, 4u + byte * 2u);
                if (lead >= 0x80u) {
                    unit = lead;
                } else if (lead == 0) {
                    unit = byte;
                } else {
                    const unsigned char next = *static_cast<const volatile unsigned char*>(source++);
                    ended = TextInput && next == 0;
                    if (next < 0x80u) {
                        unit = 0;
                    } else {
                        const unsigned index = (static_cast<unsigned>(lead) << 7) + next;
                        unit = TableUnit(converter, index * 2u - 0xfcu);
                    }
                }
                if (unit == 0) {
                    flawed = true;
                    unit = 0x5f;
                }
            }
            *reinterpret_cast<volatile Unit*>(out + written) = unit;
            ++written;
            if (unit == 0 || ended) {
                break;
            }
            const int limit = TextInput ? initialLimit : arguments.limit;
            if (written >= limit) {
                break;
            }
        }
        if constexpr (TextInput) {
            if (written == 0 || ReadUnit(out + written - 1) != 0) {
                *reinterpret_cast<volatile Unit*>(out + written) = 0;
            }
        }
    }
    return flawed ? 0u : 1u;
}

}  // namespace

void TextEncoding::NarrowValues(char* destination, unsigned limit,
                                const unsigned short* source) {
    if (destination == nullptr || source == nullptr) {
        return;
    }
    unsigned short unit = ReadUnit(source);
    unsigned taken = 0;
    const unsigned bound = limit - 1u;
    while (unit != 0 && taken < bound) {
        if (unit <= 0xffu) {
            // The native accepted-unit branch reads the low byte separately.
            *static_cast<volatile char*>(destination++) =
                *reinterpret_cast<const volatile char*>(source);
            ++taken;
        }
        ++source;
        unit = ReadUnit(source);
    }
    *static_cast<volatile char*>(destination) = 0;
}

// Private copies keep ordinary C++ spills away from the original packet.
#if defined(__x86_64__)
void TextEncoding::Narrow(char* out, unsigned limit, const unsigned short* source) {
    NarrowValues(out, limit, source);
}
#else
__attribute__((naked)) void TextEncoding::Narrow(char*, unsigned, const unsigned short*) {
    asm volatile(
        "pushl 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "addl $12, %%esp\n\t.cfi_adjust_cfa_offset -12\n\tret\n\t"
        : : [body] "i"(&TextEncoding::NarrowValues) : "memory");
}
#endif

unsigned TextEncoding::DecodeBorrowed(volatile Utf8DecodeArguments* arguments) {
    const char* source = arguments->source;
#if defined(__x86_64__)
    const int length = static_cast<int>(__builtin_strlen(source));
#else
    const int length = __builtin_bit_cast(int, str::Length(source));
#endif
    unsigned short* const out = arguments->out;
    bool flawed = false;
    unsigned written = 0;
    unsigned read = 0;
    if (length > 0) {
        do {
            if (__builtin_bit_cast(int, written) >= arguments->limit) {
                break;
            }
            const unsigned char lead =
                *reinterpret_cast<const volatile unsigned char*>(source + read++);
            unsigned short unit = lead;
            if (lead < 0x80u) {
                unit = lead;
            } else if ((lead & 0xe0u) == 0xc0u) {
                const unsigned char second =
                    *reinterpret_cast<const volatile unsigned char*>(source + read++);
                if ((second & 0xc0u) != 0x80u) {
                    --read;
                    flawed = true;
                } else {
                    unit = static_cast<unsigned short>(
                        ((lead & 0x1fu) << 6) + (second & 0x3fu));
                }
            } else if ((lead & 0xf0u) == 0xe0u) {
                const unsigned char second =
                    *reinterpret_cast<const volatile unsigned char*>(source + read);
                const unsigned char third =
                    *reinterpret_cast<const volatile unsigned char*>(source + read + 1u);
                read += 2u;
                if ((second & 0xc0u) != 0x80u || (third & 0xc0u) != 0x80u) {
                    read -= 2u;
                    flawed = true;
                } else {
                    // Retain the original unmasked lead and low-WORD result.
                    const unsigned value =
                        (((static_cast<unsigned>(lead) << 6) + (second & 0x3fu)) << 6)
                        + (third & 0x3fu);
                    unit = static_cast<unsigned short>(value);
                    if (unit >= 0xff80u) {
                        unit = static_cast<unsigned short>(value & 0xffu);
                    }
                }
                // Native 56BE1E/56BE29 restores EBX from original S+12 here.
                source = arguments->source;
            } else {
                flawed = true;
            }
            *reinterpret_cast<volatile Unit*>(out + written) = unit;
            ++written;
        } while (__builtin_bit_cast(int, read) < length);
    }
    *reinterpret_cast<volatile Unit*>(out + written) = 0;
    return flawed ? 0u : 1u;
}

#if defined(__x86_64__)
unsigned TextEncoding::DecodeUtf8Units(unsigned short* out, int limit, const char* source) {
    Utf8DecodeArguments arguments{out, limit, source};
    return DecodeBorrowed(&arguments);
}
#else
__attribute__((naked)) unsigned TextEncoding::DecodeUtf8Units(unsigned short*, int,
                                                             const char*) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret\n\t"
        : : [body] "i"(&TextEncoding::DecodeBorrowed) : "memory");
}
#endif

unsigned TextEncoding::WidenBorrowed(void* converter,
                                     volatile TableDecodeArguments* arguments) {
    return DecodeTable<false>(converter, *arguments);
}

unsigned TextEncoding::WidenInputBorrowed(void* converter,
                                          volatile TableDecodeArguments* arguments) {
    // Preserve the existing bounded input policy and its held arguments.
    TableDecodeArguments held{arguments->out, arguments->limit, arguments->source};
    return DecodeTable<true>(converter, held);
}

// Native 56BFC0 keeps ECX live across its RET12; callers use it immediately.
#if defined(__x86_64__)
unsigned TextEncoding::Widen(void* converter, unsigned short* out, int limit,
                              const unsigned char* source) {
    TableDecodeArguments arguments{out, limit, source};
    return WidenBorrowed(converter, &arguments);
}
unsigned TextEncoding::WidenInput(void* converter, unsigned short* out, int capacity,
                                   const unsigned char* source) {
    TableDecodeArguments arguments{out, capacity, source};
    return WidenInputBorrowed(converter, &arguments);
}
#else
__attribute__((naked)) unsigned NFS_THISCALL TextEncoding::Widen(
    void*, unsigned short*, int, const unsigned char*) {
    asm volatile(
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 1, -8\n\t"
        "leal 8(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 1\n\tret $12\n\t"
        : : [body] "i"(&TextEncoding::WidenBorrowed) : "memory");
}

__attribute__((naked)) unsigned NFS_THISCALL TextEncoding::WidenInput(
    void*, unsigned short*, int, const unsigned char*) {
    asm volatile(
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 1, -8\n\t"
        "leal 8(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 1\n\tret $12\n\t"
        : : [body] "i"(&TextEncoding::WidenInputBorrowed) : "memory");
}
#endif

void TextEncoding::SaveInput(void* converter, char* out, unsigned capacity,
                              const char* source) {
    if (capacity == 0) {
        return;
    }
    unsigned written = 0;
    while (*source != 0 && written < capacity - 1) {
        unsigned count = 1;
        const unsigned char byte = static_cast<unsigned char>(*source);
        if (converter != nullptr && byte >= 0x80 && BypassTable() == 0) {
            const unsigned short lead = TableUnit(converter, 4u + byte * 2u);
            if (lead != 0 && lead < 0x80 && source[1] != 0) {
                count = 2;
            }
        }
        if (count > capacity - 1 - written) {
            break;
        }
        for (unsigned index = 0; index < count; ++index) {
            out[written++] = *source++;
        }
    }
    out[written] = 0;
}

}  // namespace nfs::frontend::language

NFS_BIND_CODE(0x0056bb30, nfs::frontend::language::TextEncoding::Narrow);
NFS_DIAGNOSTIC_CODE(0x0056bb30, nfs::frontend::language::TextEncoding::Narrow);
NFS_BIND_CODE(0x0056bd40, nfs::frontend::language::TextEncoding::DecodeUtf8Units);
NFS_DIAGNOSTIC_CODE(0x0056bd40, nfs::frontend::language::TextEncoding::DecodeUtf8Units);
NFS_BIND_CODE(0x0056bfc0, nfs::frontend::language::TextEncoding::Widen);
NFS_DIAGNOSTIC_CODE(0x0056bfc0, nfs::frontend::language::TextEncoding::Widen);
