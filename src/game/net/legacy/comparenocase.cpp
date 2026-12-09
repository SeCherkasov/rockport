#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "platform/win32/collidewatch.h"

namespace nfs::b17 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

}  // namespace

}  // namespace nfs::b17


namespace nfs::stl {

// =========================================================== stl ====

using nfs::b17::At;

}  // namespace nfs::stl

namespace nfs::net {

// ======================================================= unknown ====

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

// 0x00791B00. Add up the four ints of one group. Groups start at +0x34 and
// repeat every 48 bytes, and the argument picks one -- except for 3, which is
// not a group but "all of them" and sums the twelve fields of groups 0, 1 and 2.
//
// The all-of-them arm interleaves two running sums in eax and edx and joins
// them at the end; integer addition is associative, so one loop-free sum in
// source order is the same number.
//
// Nothing bounds the argument: 4 and up read past the three groups, exactly as
// the original does.
int NFS_THISCALL SumGroup_791b00(const void* self, int group) {
    if (group == 3) {
        int total = 0;
        for (unsigned base = 0x34u; base <= 0x94u; base += 0x30u) {
            total += nfs::b17::At<int>(self, base);
            total += nfs::b17::At<int>(self, base + 4);
            total += nfs::b17::At<int>(self, base + 8);
            total += nfs::b17::At<int>(self, base + 0xc);
        }
        return total;
    }
    const unsigned base = 0x34u + static_cast<unsigned>(group) * 0x30u;
    return nfs::b17::At<int>(self, base) + nfs::b17::At<int>(self, base + 4) +
           nfs::b17::At<int>(self, base + 8) +
           nfs::b17::At<int>(self, base + 0xc);
}

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

using nfs::b17::At;

}  // namespace nfs::net

NFS_BIND_CODE(0x00791b00, nfs::net::SumGroup_791b00);
NFS_DIAGNOSTIC_CODE(0x00791b00, nfs::net::SumGroup_791b00);
