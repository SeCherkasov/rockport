#pragma once

#include "core/original.h"

namespace nfs::frontend::language {

struct Utf8DecodeArguments;
struct TableDecodeArguments;

// Existing game text conversions; these retain their original byte/unit rules.
class TextEncoding {
public:
    static void Narrow(char* destination, unsigned limit, const unsigned short* source);
    static unsigned DecodeUtf8Units(unsigned short* out, int limit, const char* source);
    static unsigned NFS_THISCALL Widen(void* converter, unsigned short* out, int limit,
                                       const unsigned char* source);
    static unsigned NFS_THISCALL WidenInput(void* converter, unsigned short* out, int capacity,
                                            const unsigned char* source);
    static void SaveInput(void* converter, char* out, unsigned capacity, const char* source);

private:
    static void NarrowValues(char* destination, unsigned limit, const unsigned short* source)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned DecodeBorrowed(volatile Utf8DecodeArguments* arguments)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned WidenBorrowed(void* converter, volatile TableDecodeArguments* arguments)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned WidenInputBorrowed(void* converter, volatile TableDecodeArguments* arguments)
        __attribute__((noipa, force_align_arg_pointer));
};

}  // namespace nfs::frontend::language
