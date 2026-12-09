#include "game/net/parameters/utf8_byte_mapping.h"
#include "core/hook.h"

namespace nfs::net {

struct __attribute__((may_alias)) Utf8ByteMapping::Arguments {
    char* volatile destination;
    volatile int capacity;
    const char* volatile source;
    volatile unsigned substitute;
    const Utf8ByteRange* volatile ranges;
};

struct __attribute__((may_alias)) Utf8ByteMapping::Scratch {
    // Native entry ESP-8. Unsupported leads leave this inherited word intact.
    volatile Utf8CodeUnit code;
    unsigned short reserved;
    char* volatile output;
};

int Utf8ByteMapping::SequenceLength(unsigned lead) {
    const unsigned char first = static_cast<unsigned char>(lead);
    if ((first & 0x80u) == 0) return 1;
    if ((first & 0xe0u) == 0xc0u) return 2;
    return (first & 0xf0u) == 0xe0u ? 3 : 4;
}

int Utf8ByteMapping::EncodeCodeUnit(unsigned char* out, unsigned code) {
    const unsigned short value = static_cast<unsigned short>(code);
    auto* const destination = static_cast<volatile unsigned char*>(out);
    if (value < 0x80u) {
        destination[0] = static_cast<unsigned char>(value);
        return 1;
    }
    if (value < 0x800u) {
        destination[1] = static_cast<unsigned char>((value & 0x3fu) | 0x80u);
        destination[0] = static_cast<unsigned char>((value >> 6) | 0xc0u);
        return 2;
    }
    destination[0] = static_cast<unsigned char>((value >> 12) | 0xe0u);
    destination[2] = static_cast<unsigned char>((value & 0x3fu) | 0x80u);
    destination[1] = static_cast<unsigned char>(((value >> 6) & 0x3fu) | 0x80u);
    return 3;
}

int Utf8ByteMapping::CountCodeUnits(const char* source) {
    const auto* const text = reinterpret_cast<const volatile unsigned char*>(source);
    if (text[0] == 0) return 0;
    unsigned consumed = 0;
    unsigned count = 0;
    do {
        consumed += static_cast<unsigned>(SequenceLength(text[consumed]));
        const unsigned char next = text[consumed];
        ++count;
        if (next == 0) break;
    } while (true);
    return __builtin_bit_cast(int, count);
}

int Utf8ByteMapping::EncodeIncoming(volatile unsigned* cells) {
    const unsigned capacity = cells[1];
    auto* const out = reinterpret_cast<unsigned char*>(cells[0]);
    const auto* source = reinterpret_cast<const volatile Utf8CodeUnit*>(cells[2]);
    unsigned short code = *source;
    const int room = __builtin_bit_cast(int, capacity - 2u);
    unsigned written = 0;
    while (code != 0 && __builtin_bit_cast(int, written) < room) {
        written += static_cast<unsigned>(EncodeCodeUnit(out + written, code));
        ++source;
        code = *source;
    }
    out[written] = 0;
    return __builtin_bit_cast(int, written + 1u);
}

int Utf8ByteMapping::EncodeMappedIncoming(volatile unsigned* cells) {
    const unsigned capacity = cells[1];
    auto* const out = reinterpret_cast<unsigned char*>(cells[0]);
    const auto* source = reinterpret_cast<const volatile unsigned char*>(cells[2]);
    unsigned char current = *source;
    const int room = __builtin_bit_cast(int, capacity - 2u);
    unsigned written = 0;
    if (current != 0) {
        const auto* const table = reinterpret_cast<const volatile Utf8CodeUnit*>(cells[3]);
        while (__builtin_bit_cast(int, written) < room) {
            written += static_cast<unsigned>(EncodeCodeUnit(out + written, table[current]));
            current = source[1];
            ++source;
            if (current == 0) break;
        }
    }
    out[written] = 0;
    return __builtin_bit_cast(int, written + 1u);
}

int Utf8ByteMapping::ReplaceIncoming(volatile unsigned* cells) {
    const auto* const text = reinterpret_cast<const volatile unsigned char*>(cells[2]);
    unsigned char current = text[0];
    unsigned consumed = 0;
    if ((current & 0x80u) == 0) {
        while (current != 0) {
            current = text[consumed + 1u];
            ++consumed;
            if ((current & 0x80u) != 0) break;
        }
    }
    current = text[consumed];
    if (current == 0) return 0;
    const unsigned char replacement = *reinterpret_cast<const volatile unsigned char*>(&cells[3]);
    auto* const out = reinterpret_cast<volatile unsigned char*>(cells[0]);
    unsigned written = consumed;
    for (;;) {
        const unsigned capacity = cells[1];
        if (__builtin_bit_cast(int, written) >= __builtin_bit_cast(int, capacity)) break;
        if ((current & 0x80u) == 0) {
            out[written] = current;
            ++written;
            ++consumed;
        } else {
            consumed += static_cast<unsigned>(SequenceLength(current));
            if (replacement != 0) {
                out[written] = replacement;
                ++written;
            }
        }
        current = text[consumed];
        if (current == 0) break;
    }
    out[written] = 0;
    return __builtin_bit_cast(int, written + 1u);
}

int Utf8ByteMapping::EncodeCodeUnits(unsigned char*, int, const Utf8CodeUnit*) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tlea 4(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&EncodeIncoming) : "eax", "ecx", "edx", "memory", "cc");
}

int Utf8ByteMapping::EncodeMappedBytes(unsigned char*, int, const unsigned char*, const Utf8CodeUnit*) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tlea 4(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&EncodeMappedIncoming) : "eax", "ecx", "edx", "memory", "cc");
}

int Utf8ByteMapping::ReplaceMultibyte(char*, int, const char*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tlea 4(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&ReplaceIncoming) : "eax", "ecx", "edx", "memory", "cc");
}

int Utf8ByteMapping::DropMultibyte(char*, int, const char*) {
    asm volatile("mov 12(%%esp),%%eax\n\tmov 8(%%esp),%%ecx\n\tmov 4(%%esp),%%edx\n\t"
        "push $0\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tlea 16(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -16\n\tret"
        :: [body] "i" (&ReplaceMultibyte) : "eax", "ecx", "edx", "memory", "cc");
}

int Utf8ByteMapping::DecodeOne(const unsigned char* source, volatile Utf8CodeUnit* code) {
    const auto* const observed = static_cast<const volatile unsigned char*>(source);
    const unsigned lead = observed[0];
    if ((lead & 0x80u) == 0) {
        *code = static_cast<unsigned short>(lead);
        return 1;
    }
    if ((lead & 0xe0u) == 0xc0u) {
        const unsigned next = observed[1];
        *code = static_cast<unsigned short>(((lead & 0x1fu) << 6) | (next & 0x3fu));
        return 2;
    }
    if ((lead & 0xf0u) == 0xe0u) {
        const unsigned third = observed[2];
        const unsigned second = observed[1];
        *code = static_cast<unsigned short>((((lead << 12) | third) & 0xff3fu) |
                                             ((second & 0x3fu) << 6));
        return 3;
    }
    return 4;
}

int Utf8ByteMapping::MapOne(unsigned char* out, const Utf8ByteRange* range,
                           unsigned substitute, unsigned code) {
    const unsigned char fallback = static_cast<unsigned char>(substitute);
    const unsigned short wanted = static_cast<unsigned short>(code);
    unsigned high = range->high;
    while (high != 0) {
        if (wanted >= range->low && wanted <= high) {
            const auto* const low = reinterpret_cast<const volatile Utf8CodeUnit*>(&range->low);
            const unsigned short index = static_cast<unsigned short>(wanted - *low);
            const auto* const map = static_cast<const volatile unsigned char*>(range->map);
            const unsigned char mapped = map[index];
            *out = mapped == 0xffu && fallback != 0 ? fallback : mapped;
            return 1;
        }
        ++range;
        high = range->high;
    }
    if (fallback == 0) return 0;
    *out = fallback;
    return 1;
}

int Utf8ByteMapping::FoldIncoming(Arguments* arguments, Scratch* scratch) {
    static_assert(sizeof(Arguments) == 20);
    static_assert(offsetof(Arguments, capacity) == 4);
    static_assert(offsetof(Arguments, source) == 8);
    static_assert(offsetof(Arguments, substitute) == 12);
    static_assert(offsetof(Arguments, ranges) == 16);
    static_assert(sizeof(Scratch) == 8);
    static_assert(offsetof(Scratch, output) == 4);
    const int capacity = arguments->capacity;
    const char* const initial = arguments->source;
    const unsigned char lead = *static_cast<const volatile unsigned char*>(
        static_cast<const void*>(initial));
    arguments->capacity = __builtin_bit_cast(int, static_cast<unsigned>(capacity) - 1u);
    unsigned written = 0;
    unsigned consumed = 0;
    if (lead != 0) {
        const auto* const substitute = reinterpret_cast<const volatile unsigned char*>(
            &arguments->substitute);
        unsigned char fallback = *substitute;
        while (__builtin_bit_cast(int, written) < arguments->capacity) {
            const auto* const source = reinterpret_cast<const unsigned char*>(arguments->source);
            const int used = DecodeOne(source + consumed, &scratch->code);
            const Utf8ByteRange* range = arguments->ranges;
            const unsigned firstHigh = range->high;
            consumed += static_cast<unsigned>(used);
            char* const output = arguments->destination + written;
            scratch->output = output;
            bool matched = false;
            unsigned short wanted = 0;
            if (firstHigh != 0) {
                wanted = scratch->code;
                for (;;) {
                    if (wanted >= range->low && wanted <= range->high) {
                        matched = true;
                        break;
                    }
                    ++range;
                    if (range->high == 0) break;
                }
            }
            unsigned advanced = reinterpret_cast<unsigned>(output);
            if (matched) {
                const auto* const low = reinterpret_cast<const volatile Utf8CodeUnit*>(&range->low);
                const unsigned short index = static_cast<unsigned short>(wanted - *low);
                const auto* const map = static_cast<const volatile unsigned char*>(range->map);
                fallback = *substitute;
                const unsigned char mapped = map[index];
                *output = static_cast<char>(mapped == 0xffu && fallback != 0 ? fallback : mapped);
                ++advanced;
            } else {
                if (firstHigh != 0) fallback = *substitute;
                if (fallback != 0) {
                    *output = static_cast<char>(fallback);
                    ++advanced;
                }
            }
            // The native difference rereads its saved pointer after the byte
            // write, including a destination that overlaps that scratch cell.
            written += advanced - reinterpret_cast<unsigned>(scratch->output);
            const char* const freshSource = arguments->source;
            if (static_cast<const volatile char*>(freshSource)[consumed] == 0) break;
        }
    }
    char* const destination = arguments->destination;
    destination[written] = 0;
    return __builtin_bit_cast(int, written + 1u);
}

int Utf8ByteMapping::DecodeEntry() {
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tlea 8(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret"
        :: [body] "i" (&DecodeOne) : "eax", "ecx", "edx", "memory", "cc");
}

int Utf8ByteMapping::MapEntry(unsigned) {
    asm volatile("push 4(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tlea 16(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -16\n\tret"
        :: [body] "i" (&MapOne) : "eax", "ecx", "edx", "memory", "cc");
}

int Utf8ByteMapping::Fold(char*, int, const char*, unsigned, const Utf8ByteRange*) {
    asm volatile("sub $8,%%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
        "lea (%%esp),%%edx\n\tlea 12(%%esp),%%eax\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tlea 16(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -16\n\tret"
        :: [body] "i" (&FoldIncoming) : "eax", "ecx", "edx", "memory", "cc");
}

} // namespace nfs::net

NFS_BIND_CODE(0x0083db90, nfs::net::Utf8ByteMapping::DecodeEntry);
NFS_DIAGNOSTIC_CODE(0x0083db90, nfs::net::Utf8ByteMapping::DecodeEntry);
NFS_BIND_CODE(0x0083dc70, nfs::net::Utf8ByteMapping::MapEntry);
NFS_DIAGNOSTIC_CODE(0x0083dc70, nfs::net::Utf8ByteMapping::MapEntry);
NFS_BIND_CODE(0x0083df40, nfs::net::Utf8ByteMapping::Fold);
NFS_DIAGNOSTIC_CODE(0x0083df40, nfs::net::Utf8ByteMapping::Fold);
NFS_BIND_CODE(0x0083db60, nfs::net::Utf8ByteMapping::SequenceLength);
NFS_DIAGNOSTIC_CODE(0x0083db60, nfs::net::Utf8ByteMapping::SequenceLength);
NFS_BIND_CODE(0x0083dc10, nfs::net::Utf8ByteMapping::EncodeCodeUnit);
NFS_DIAGNOSTIC_CODE(0x0083dc10, nfs::net::Utf8ByteMapping::EncodeCodeUnit);
NFS_BIND_CODE(0x0083dcd0, nfs::net::Utf8ByteMapping::ReplaceMultibyte);
NFS_DIAGNOSTIC_CODE(0x0083dcd0, nfs::net::Utf8ByteMapping::ReplaceMultibyte);
NFS_BIND_CODE(0x0083dd50, nfs::net::Utf8ByteMapping::CountCodeUnits);
NFS_DIAGNOSTIC_CODE(0x0083dd50, nfs::net::Utf8ByteMapping::CountCodeUnits);
NFS_BIND_CODE(0x0083dda0, nfs::net::Utf8ByteMapping::EncodeCodeUnits);
NFS_DIAGNOSTIC_CODE(0x0083dda0, nfs::net::Utf8ByteMapping::EncodeCodeUnits);
NFS_BIND_CODE(0x0083dea0, nfs::net::Utf8ByteMapping::EncodeMappedBytes);
NFS_DIAGNOSTIC_CODE(0x0083dea0, nfs::net::Utf8ByteMapping::EncodeMappedBytes);
NFS_BIND_CODE(0x0083e000, nfs::net::Utf8ByteMapping::DropMultibyte);
NFS_DIAGNOSTIC_CODE(0x0083e000, nfs::net::Utf8ByteMapping::DropMultibyte);
