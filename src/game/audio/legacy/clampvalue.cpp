#include "core/hook.h"
#include "core/original.h"

// Integer clamp of a value handed in eax, twice in the sound library's
// address run (0x008195B2 and 0x0081E541, the latter between
// audio/devicetables.cpp bodies). No reference to either is left in the
// image; placed with the sound library by that run.

namespace nfs::audio {

// 0x0081E541, 22 bytes (and its instruction-for-instruction twin 0x008195B2,
// 22 bytes). Clamps the signed value in eax to [low, high]: below `low`
// answers `low` (`jge` at 0x0081E545), above `high` answers `high` (`jle`
// at 0x0081E550), otherwise the value. eax in, two stack words, caller
// cleans: NFS_REGPARM3 with edx and ecx unread, bare `ret`.
int NFS_REGPARM3 Clamp_81e541(int value, int /*edx*/, int /*ecx*/, int low,
                              int high) {
    if (value < low) {
        return low;
    }
    if (value > high) {
        return high;
    }
    return value;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081e541, nfs::audio::Clamp_81e541);
NFS_DIAGNOSTIC_CODE(0x0081e541, nfs::audio::Clamp_81e541);
NFS_BIND_CODE(0x008195b2, nfs::audio::Clamp_81e541);
NFS_DIAGNOSTIC_CODE(0x008195b2, nfs::audio::Clamp_81e541);
