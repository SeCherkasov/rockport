#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// Next to egami/shape.cpp: the run 0x007E88F0..0x007EA5EC of the EAGL shape
// library. The body below has no caller in the image (no call, jump or
// address refers to it); it sits between 0x007E88F0 and 0x007E89D0 and is
// the record search 0x007E89D0 writes out inline for its second layout --
// a word at +0x00 and a byte at +0x03 of four-byte records.

namespace nfs::egami {
namespace {

// 0x007E89A0, 38 bytes. Walks `count` four-byte records (signed count,
// `test edx,edx; jle` and `cmp eax,edx; jl`) and answers the first whose
// word at +0x00 (zero-extended) equals the word key and whose byte at +0x03
// (zero-extended) equals the byte key, both compared as whole registers;
// null when none does. Records in ecx, count in edx, byte key in esi, word
// key in edi, all four read before any write; nothing on the stack, bare
// `ret`, the answer in eax.
unsigned char* FindRecordBody_7e89a0(unsigned char* records, int count,
                                     unsigned byteKey, unsigned wordKey) {
    for (int i = 0; i < count; ++i) {
        unsigned char* const record = records + i * 4;
        if (*reinterpret_cast<unsigned short*>(record) == wordKey &&
            record[3] == byteKey) {
            return record;
        }
    }
    return nullptr;
}

}  // namespace

NFS_TAKE_ECX_EDX_ESI_EDI_CDECL_R(0, unsigned char*, FindRecord_7e89a0,
                                 ([[maybe_unused]] unsigned char* records,
                                  [[maybe_unused]] int count,
                                  [[maybe_unused]] unsigned byteKey,
                                  [[maybe_unused]] unsigned wordKey),
                                 FindRecordBody_7e89a0)

}  // namespace nfs::egami

NFS_BIND_CODE(0x007e89a0, nfs::egami::FindRecord_7e89a0);
NFS_DIAGNOSTIC_CODE(0x007e89a0, nfs::egami::FindRecord_7e89a0);
