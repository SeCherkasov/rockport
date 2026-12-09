#include "game/runtime/processor_features.h"
#include "platform/threads.h"
#include "core/hook.h"
#include "core/original.h"




// ClassifyHost, EA library unit 21.

namespace nfs::audio {
// ---------------------------------------------------------------------------
// 0x00825B6E -- classify the host operating system into the flag word the
// game uses for it.
//
// No arguments, `ret` with no operand, answer in eax.
//
//   * 1 to begin with, and 3 instead when the second probe says the second
//     bit is set and the host is not Windows 95;
//   * bit 2 (0x4) added when the third probe says the top bit is set.
//
// The version comes from the import at 0x008900E0 -- GetVersionExA -- given a
// 0xA4-byte frame whose first word is set to 0x94, the size of OSVERSIONINFOA.
// The two fields read afterwards are at +0x10 and +0x08 of that structure,
// which are dwPlatformId and dwMinorVersion: platform 1 with minor 0 is
// Windows 95, and that is the only thing the flag `edi` remembers.
//
// 0x00825B1C answers whether the probe is available at all; a zero there ends
// the function at the initial 1. 0x00825B46 fills the sixteen-byte record at
// [ebp-0x10] for the key it is given -- 0, 1, and 0x80000001 in turn -- and
// the tests afterwards read the flag byte at +0x0F of that record and the
// count word at +0x00. Both are cdecl and both `ret 0`.
//
// The first probe is also a range check: `cmp [ebp-0x10],esi / jb` against
// esi = 1 leaves the function at 1 when the record answers a count of zero.
// ---------------------------------------------------------------------------
namespace {

struct VersionInfo {
    unsigned size;
    unsigned major;
    unsigned minor;
    unsigned build;
    unsigned platform;
    char service_pack[128];
};

struct ProbeRecord {
    unsigned count;
    unsigned word_one;
    unsigned word_two;
    unsigned char byte_c;
    unsigned char byte_d;
    unsigned char byte_e;
    unsigned char flags;
};
static_assert(sizeof(ProbeRecord) == sizeof(::nfs::runtime::CpuIdRegisters));

}  // namespace

int ClassifyHost_825b6e(void) {
    VersionInfo info;
    info.size = 0x94u;
    ::nfs::platform::ReadHostVersion(&info);

    const bool windows95 = (info.platform == 1u) && (info.minor == 0u);

    if (::nfs::runtime::CpuId::ProbeSavedRegisters() == 0) {
        return 1;
    }

    ProbeRecord record;
    ::nfs::runtime::CpuId::ReadRegisterOrder(
        reinterpret_cast<::nfs::runtime::CpuIdRegisters*>(&record), 0u);
    if (record.count < 1u) {
        return 1;
    }

    int answer = 1;
    ::nfs::runtime::CpuId::ReadRegisterOrder(
        reinterpret_cast<::nfs::runtime::CpuIdRegisters*>(&record), 1u);
    if ((record.flags & 0x02u) != 0 && !windows95) {
        answer = 3;
    }

    ::nfs::runtime::CpuId::ReadRegisterOrder(
        reinterpret_cast<::nfs::runtime::CpuIdRegisters*>(&record), 0x80000001u);
    if ((record.flags & 0x80u) != 0) {
        answer |= 4;
    }
    return answer;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00825b6e, nfs::audio::ClassifyHost_825b6e);
NFS_DIAGNOSTIC_CODE(0x00825b6e, nfs::audio::ClassifyHost_825b6e);
