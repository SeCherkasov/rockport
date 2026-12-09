#include "core/hook.h"
#include "core/preserve.h"

// The length of the common prefix of two byte runs, the first run and the
// limit handed in registers. Placed by its neighbours in the file layer
// (file/queueleaves.cpp 0x0064D950 and 0x0064DA20, file/resources.cpp).

namespace nfs::file {
namespace {

// A word read at any byte address, as the original's `mov ebp,[ebx+ecx]`
// does.
typedef unsigned __attribute__((may_alias, aligned(1))) LooseWord64d9b0;

// 0x0064D9B0, 80 bytes. Counts how many leading bytes of `other` (the
// one stack word) equal those of `run` (esi), up to `limit` (edi, signed
// compares): first four at a time while count + 3 < limit (`cmp edi,3;
// jle` guards the first step, `lea ebp,[edx+ecx]; cmp ebp,edi; jl` the
// rest), stopping at the first unequal word; then byte by byte while
// count < limit. Run in esi, limit in edi, both read before any write;
// cdecl, bare `ret`, the count in eax. No call site or reference remains
// in the image.
int MatchBody_64d9b0(const unsigned char* run, int limit,
                     const unsigned char* other) {
    int count = 0;
    while (count + 3 < limit) {
        const LooseWord64d9b0 left =
            *reinterpret_cast<const LooseWord64d9b0*>(other + count);
        const LooseWord64d9b0 right =
            *reinterpret_cast<const LooseWord64d9b0*>(run + count);
        if (left != right) {
            break;
        }
        count += 4;
    }
    while (count < limit) {
        if (other[count] != run[count]) {
            break;
        }
        ++count;
    }
    return count;
}

}  // namespace

NFS_TAKE_ESI_EDI_CDECL_R(1, int, Match_64d9b0,
                         ([[maybe_unused]] const unsigned char* run,
                          [[maybe_unused]] int limit,
                          [[maybe_unused]] const unsigned char* other),
                         MatchBody_64d9b0)

}  // namespace nfs::file

NFS_BIND_CODE(0x0064d9b0, nfs::file::Match_64d9b0);
NFS_DIAGNOSTIC_CODE(0x0064d9b0, nfs::file::Match_64d9b0);
