#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Assign, Clear, Construct, Pair, zSpeech.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00703200, 17 bytes. Empty ring: words +0x00 and +0x04 zero, +0x08
// pointing at itself. Thiscall, `ret`.
void NFS_THISCALL Clear_703200(void* self) {
    At<unsigned>(self, 0x0u) = 0u;
    At<unsigned>(self, 0x4u) = 0u;
    At<void*>(self, 0x8u) = self;
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x00703220, 18 bytes. The pair of words +0x00 (eax) and +0x04 (edx),
// or zero when the word at +0x08 points at this. Thiscall, `ret`.
unsigned long long NFS_THISCALL Pair_703220(void* self) {
    if (At<void*>(self, 0x8u) == self) {
        return 0u;
    }
    return static_cast<unsigned long long>(At<unsigned>(self, 0x0u)) |
           static_cast<unsigned long long>(At<unsigned>(self, 0x4u)) << 32;
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x007032E0, 18 bytes. Stores the second word at +0x00 and the first at
// +0x04. Thiscall, two stack words, `ret 0x8`, answers this.
void* NFS_THISCALL Assign_7032e0(void* self, unsigned high, unsigned low) {
    At<unsigned>(self, 0x0u) = low;
    At<unsigned>(self, 0x4u) = high;
    return self;
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x00703300, 16 bytes. Constructor: words +0x00, +0x04 and +0x0C zero,
// +0x08 pointing at itself. Thiscall, `ret`, answers this.
void* NFS_THISCALL Construct_703300(void* self) {
    At<unsigned>(self, 0x0u) = 0u;
    At<unsigned>(self, 0x4u) = 0u;
    At<void*>(self, 0x8u) = self;
    At<unsigned>(self, 0xcu) = 0u;
    return self;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00703200, nfs::audio::Clear_703200);
NFS_DIAGNOSTIC_CODE(0x00703200, nfs::audio::Clear_703200);
NFS_BIND_CODE(0x00703220, nfs::audio::Pair_703220);
NFS_DIAGNOSTIC_CODE(0x00703220, nfs::audio::Pair_703220);
NFS_BIND_CODE(0x007032e0, nfs::audio::Assign_7032e0);
NFS_DIAGNOSTIC_CODE(0x007032e0, nfs::audio::Assign_7032e0);
NFS_BIND_CODE(0x00703300, nfs::audio::Construct_703300);
NFS_DIAGNOSTIC_CODE(0x00703300, nfs::audio::Construct_703300);
