#include "core/hook.h"
#include "core/original.h"

// A setter of two half-words of a sound record. Nothing refers to it; it
// sits in unassigned_22.obj among the sound device bodies
// (audio/devices.cpp, audio/sndcommands.cpp), which is the placement's
// evidence -- the body itself only stores.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0082D6A0, 28 bytes. The low byte of the second argument, sign-extended
// (`movsx cx, BYTE PTR`), goes to the half-word at +0x2A; the fourth, when
// it is not negative, to the half-word at +0x2C. The third is not read;
// eax is left holding the record. cdecl, four words, bare `ret`.
void* SetFields_82d6a0(void* record, int low, int /*unused*/, int value) {
    At<short>(record, 0x2a) = static_cast<signed char>(low);
    if (value >= 0) {
        At<short>(record, 0x2c) = static_cast<short>(value);
    }
    return record;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0082d6a0, nfs::audio::SetFields_82d6a0);
NFS_DIAGNOSTIC_CODE(0x0082d6a0, nfs::audio::SetFields_82d6a0);
