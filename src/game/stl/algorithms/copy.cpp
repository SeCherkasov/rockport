#include "game/stl/algorithms/fillrecords.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/opaque.h"
#include <cstdarg>

namespace nfs::stl {

// Shared copy and fill operations used by the wide vector instantiations.

// 0x006DA080 and 0x006EC370, cdecl uninitialized-copy over 0x18- and
// 0x10-byte elements: `[first,last)` into `dest`, guarded every iteration on
// `dest != nullptr` exactly as the disassembly re-tests it (the guard only
// ever bites on the first iteration in practice, since `dest` stops being
// null the moment it is advanced, but the original re-tests it every time
// and so does this). Both read only the three arguments they declare; the
// original dispatch-tag and allocator arguments are never read.
// 0x006F08F0 is a byte-identical twin of 0x006EC370 with the same branch targets.
void* CopySixWordRecordsIntoStorage(const void* firstBytes, const void* lastBytes, void* destBytes) {
    auto* first = static_cast<const unsigned*>(firstBytes);
    auto* const last = static_cast<const unsigned*>(lastBytes);
    auto* dest = static_cast<unsigned*>(destBytes);
    if (first == last) return dest;
    do {
        if (dest != nullptr) {
            dest[0] = first[0];
            dest[1] = first[1];
            dest[2] = first[2];
            dest[3] = first[3];
            dest[4] = first[4];
            dest[5] = first[5];
        }
        first += 6;
        dest += 6;
    } while (first != last);
    return dest;
}

// 0x006DD9D0, cdecl. Broadcasts one 0x18-byte `value` record into `count`
// consecutive slots starting at `dest` (the source is never advanced), same
// per-iteration `dest != nullptr` guard as the copies above. Named callers
// use the resulting destination; the native entry has a separate zero path.
void* FillSixWordRecords(void* dest, unsigned count, const void* value) {
    auto* out = static_cast<unsigned char*>(dest);
    if (count == 0u) return out;
    const auto* src = static_cast<const unsigned char*>(value);
    do {
        if (out != nullptr) {
            reinterpret_cast<unsigned*>(out)[0] = reinterpret_cast<const unsigned*>(src)[0];
            reinterpret_cast<unsigned*>(out)[1] = reinterpret_cast<const unsigned*>(src)[1];
            reinterpret_cast<unsigned*>(out)[2] = reinterpret_cast<const unsigned*>(src)[2];
            reinterpret_cast<unsigned*>(out + 0xc)[0] =
                reinterpret_cast<const unsigned*>(src + 0xc)[0];
            reinterpret_cast<unsigned*>(out + 0xc)[1] =
                reinterpret_cast<const unsigned*>(src + 0xc)[1];
            reinterpret_cast<unsigned*>(out + 0xc)[2] =
                reinterpret_cast<const unsigned*>(src + 0xc)[2];
        }
        out += 0x18;
        --count;
    } while (count != 0u);
    return out;
}

unsigned* CopyFourWordRecordsIntoStorage(unsigned* first, unsigned* last, unsigned* dest) {
    if (first == last) return dest;
    do {
        if (dest != nullptr) {
            dest[0] = first[0];
            dest[1] = first[1];
            dest[2] = first[2];
            dest[3] = first[3];
        }
        first += 4;
        dest += 4;
    } while (first != last);
    return dest;
}

// 0x006DD9D0 returns without writing EAX when the count is zero.
__attribute__((naked, noipa)) void* FillSixWordRecordsEntry(void*, unsigned, const void*) {
    asm volatile("movl 8(%%esp), %%edx\n\ttestl %%edx, %%edx\n\t"
                 "jnz %P0\n\tret" : : "i"(&FillSixWordRecords) : "memory");
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x006da080, nfs::stl::CopySixWordRecordsIntoStorage);
NFS_DIAGNOSTIC_CODE(0x006da080, nfs::stl::CopySixWordRecordsIntoStorage);
NFS_BIND_CODE(0x006dd9d0, nfs::stl::FillSixWordRecordsEntry);
NFS_DIAGNOSTIC_CODE(0x006dd9d0, nfs::stl::FillSixWordRecordsEntry);
NFS_BIND_CODE(0x006ec370, nfs::stl::CopyFourWordRecordsIntoStorage);
NFS_DIAGNOSTIC_CODE(0x006ec370, nfs::stl::CopyFourWordRecordsIntoStorage);
NFS_BIND_CODE(0x006f08f0, nfs::stl::CopyFourWordRecordsIntoStorage);
NFS_DIAGNOSTIC_CODE(0x006f08f0, nfs::stl::CopyFourWordRecordsIntoStorage);
