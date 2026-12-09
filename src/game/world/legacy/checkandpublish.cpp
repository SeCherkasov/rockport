#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "game/world/original_data/objects.h"

namespace nfs::shape6 {

// A header is recognised by the word in front of it, the body is published and
// the count of records in it worked out. The original divides by multiplying:
// the constant and the shift are what the compiler chose for the divisor, and
// they are kept as they stand rather than turned back into a division.
template <unsigned Tag, auto Base, unsigned Magic, unsigned Shift,
          auto Count>
unsigned CheckAndPublish(unsigned* record) {
    if (record[0] != Tag) {
        return 0u;
    }
    *reinterpret_cast<unsigned**>(Base.Address()) = record + 2;
    *reinterpret_cast<unsigned*>(Count.Address()) =
        static_cast<unsigned>(
            (static_cast<unsigned long long>(Magic) * record[1]) >> 32)
        >> Shift;
    return 1u;
}

}  // namespace nfs::shape6

namespace {

NFS_BIND_CODE(0x007228b0,
    nfs::shape6::CheckAndPublish<
        0x34201u, NFS_COPY_LOCATION(bss_009A3A14), 0x38e38e39u, 0x6u,
        NFS_COPY_LOCATION(bss_009A3A18)>);
NFS_DIAGNOSTIC_CODE(0x007228b0,
    nfs::shape6::CheckAndPublish<
        0x34201u, NFS_COPY_LOCATION(bss_009A3A14), 0x38e38e39u, 0x6u,
        NFS_COPY_LOCATION(bss_009A3A18)>);

}  // namespace
