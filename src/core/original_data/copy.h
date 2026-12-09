// Original data definitions shared by the Windows and Linux builds.
//
// Historical addresses name subsections for the comparison tools. Their
// order and distance from other subsections are not part of the contract.
// Put fields that must stay together in one object and check its layout.
#pragma once

#include <cstddef>
#include <cstdint>

// An object of .rdata, .data or the zero-filled tail of .data at the
// original's address `address` (0x + eight upper-case digits).
#define NFS_COPY_RDATA(address) \
    __attribute__((section(".ordata$" #address), used, aligned(4))) extern
#define NFS_COPY_DATA(address) \
    __attribute__((section(".odata$" #address), used, aligned(4)))
#define NFS_COPY_BSS(address) \
    __attribute__((section(".obss$" #address), used, aligned(4)))

// The object's symbol: its label as is.
#define NFS_COPY_NAME(name) name __asm__(#name)

// Another object of the copy, for a pointer to it: `name_ref + offset`.
#define NFS_COPY_REF(name) \
    extern unsigned char name##_ref[] __asm__(#name)

// The original's code at decimal address `decimal`, for a pointer to it.
#define NFS_COPY_CODE(decimal) \
    void nfs_code_##decimal() __asm__("nfs_code_" #decimal)

// A label inside a subsection that holds more than one object: the
// object's symbol at `offset` into the subsection's variable.
#define NFS_COPY_ALIAS(name, group, offset) \
    asm(".globl " #name "\n\t.set " #name ", " #group "+" #offset)

// A pointer field: to the original's code, to data.
using NfsCodePtr = void (*)();
using NfsPtr = void*;

// A double or 64-bit word at four, as the original lays them out: once GCC
// has seen a declaration of a plain `double`, it aligns the definition to
// eight whatever `aligned(4)` says, and every object is declared before it
// is defined (objects.h). A typedef that lowers the alignment keeps four.
typedef double NfsDouble __attribute__((aligned(4)));
typedef uint64_t NfsU64 __attribute__((aligned(4)));
typedef int64_t NfsI64 __attribute__((aligned(4)));

// The ten-byte x87 memory encoding, without compiler-specific long double padding.
struct __attribute__((packed)) NfsX87Float80 {
    uint64_t significand;
    uint16_t sign_exponent;
};
static_assert(sizeof(NfsX87Float80) == 10);
static_assert(offsetof(NfsX87Float80, sign_exponent) == 8);

// `const` of an object of .rdata, as objects.h declares it: in the file
// that defines it, so that the declaration is checked against the
// definition; everywhere else nothing. GCC takes a `const` object for one
// no call can change and moves or merges its loads across calls
// (Agree_427900); the original reloads it where it reads it, and so did the
// address that named it before.
#ifdef NFS_COPY_DEFINITIONS
#define NFS_COPY_READONLY const
#else
#define NFS_COPY_READONLY
#endif
