#pragma once
#include <cstddef>

namespace nfs::net {

using Utf8CodeUnit = unsigned short __attribute__((may_alias));
struct __attribute__((may_alias)) Utf8ByteRange {
    volatile unsigned low;
    volatile unsigned high;
    const unsigned char* volatile map;
};
static_assert(sizeof(Utf8ByteRange) == 12);
static_assert(offsetof(Utf8ByteRange, high) == 4);
static_assert(offsetof(Utf8ByteRange, map) == 8);

class Utf8ByteMapping final {
public:
    __attribute__((regparm(3), noipa, force_align_arg_pointer))
    static int SequenceLength(unsigned lead);
    // Store order is trailing/leading for two bytes, leading/trailing/middle
    // for three. Only the low sixteen bits of code participate.
    __attribute__((noipa, force_align_arg_pointer))
    static int EncodeCodeUnit(unsigned char* out, unsigned code);
    __attribute__((noipa, force_align_arg_pointer))
    static int CountCodeUnits(const char* source);
    __attribute__((naked))
    static int EncodeCodeUnits(unsigned char* out, int capacity, const Utf8CodeUnit* source);
    __attribute__((naked))
    static int EncodeMappedBytes(unsigned char* out, int capacity,
                                 const unsigned char* source, const Utf8CodeUnit* table);
    // The leading ASCII run is already in place and is skipped, not copied.
    // Entirely ASCII input returns zero without touching the destination.
    __attribute__((naked))
    static int ReplaceMultibyte(char* out, int capacity, const char* source, unsigned replacement);
    __attribute__((naked))
    static int DropMultibyte(char* out, int capacity, const char* source);
    // The native decoder accepts unchecked continuation bytes and writes nothing
    // for unsupported lead bytes; those still consume four bytes.
    __attribute__((noipa, force_align_arg_pointer))
    static int DecodeOne(const unsigned char* source, volatile Utf8CodeUnit* code);
    __attribute__((noipa, force_align_arg_pointer))
    static int MapOne(unsigned char* out, const Utf8ByteRange* ranges,
                       unsigned substitute, unsigned code);
    // cdecl5, including the native mutable capacity cell and inherited scratch word.
    __attribute__((naked))
    static int Fold(char* destination, int capacity, const char* source,
                     unsigned substitute, const Utf8ByteRange* ranges);
    __attribute__((naked)) static int DecodeEntry();
    __attribute__((naked)) static int MapEntry(unsigned code);
private:
    struct Arguments;
    struct Scratch;
    __attribute__((noipa, force_align_arg_pointer))
    static int FoldIncoming(Arguments* arguments, Scratch* scratch);
    __attribute__((noipa, force_align_arg_pointer))
    static int EncodeIncoming(volatile unsigned* cells);
    __attribute__((noipa, force_align_arg_pointer))
    static int EncodeMappedIncoming(volatile unsigned* cells);
    __attribute__((noipa, force_align_arg_pointer))
    static int ReplaceIncoming(volatile unsigned* cells);
};

} // namespace nfs::net
