#include "game/string/formatting/formatter.h"
#include "core/hook.h"
namespace nfs::str::format {
namespace {
// The incoming frame is a byte pack, not an array of aligned C++ objects.
using Word = unsigned __attribute__((may_alias, aligned(1)));
using Half = unsigned short __attribute__((may_alias, aligned(1)));
}

int ArgumentWords::TakeWord(char** cursor) {
    char* const next = *cursor + 4;
    *cursor = next;
    __asm__ volatile("" : : : "memory");
    return __builtin_bit_cast(int, *reinterpret_cast<const volatile Word*>(next - 4));
}

unsigned long long ArgumentWords::TakePair(char** cursor) {
    char* const next = *cursor + 8;
    *cursor = next;
    __asm__ volatile("" : : : "memory");
    const unsigned low = *reinterpret_cast<const volatile Word*>(next - 8);
    const unsigned high = *reinterpret_cast<const volatile Word*>(next - 4);
    return (static_cast<unsigned long long>(high) << 32) | low;
}

unsigned short ArgumentWords::TakeHalf(char** cursor) {
    char* const next = *cursor + 4;
    *cursor = next;
    __asm__ volatile("" : : : "memory");
    return *reinterpret_cast<const volatile Half*>(next - 4);
}

}
NFS_BIND_CODE(0x007d22b0, nfs::str::format::ArgumentWords::TakeWord);
NFS_DIAGNOSTIC_CODE(0x007d22b0, nfs::str::format::ArgumentWords::TakeWord);
NFS_BIND_CODE(0x00860090, nfs::str::format::ArgumentWords::TakeWord);
NFS_DIAGNOSTIC_CODE(0x00860090, nfs::str::format::ArgumentWords::TakeWord);  // Shared argument reader for the wide formatter.
NFS_BIND_CODE(0x007d22d0, nfs::str::format::ArgumentWords::TakePair);
NFS_DIAGNOSTIC_CODE(0x007d22d0, nfs::str::format::ArgumentWords::TakePair);
NFS_BIND_CODE(0x008600b0, nfs::str::format::ArgumentWords::TakePair);
NFS_DIAGNOSTIC_CODE(0x008600b0, nfs::str::format::ArgumentWords::TakePair);  // Shared argument reader for the wide formatter.
NFS_BIND_CODE(0x007d22f0, nfs::str::format::ArgumentWords::TakeHalf);
NFS_DIAGNOSTIC_CODE(0x007d22f0, nfs::str::format::ArgumentWords::TakeHalf);
