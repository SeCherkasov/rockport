#include "core/hook.h"
#include "core/original.h"

// Handlers the voice set-up in audio/voice.cpp (0x0081F026) stores into
// a voice record: +0x70 = 0x008235D9 and +0x7C = 0x00823654. Each walks
// the record's list of member indices (a byte count at +0, signed half
// words from +4) and hands every member and the value to its setter.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x00826131 and 0x0082621F: cdecl, two words (member index, value).
using Member82Fn = void(int index, int value);

// The walk both handlers share. eax leaves holding the count after a
// non-empty walk; an empty one leaves it untouched in the original, 0 here.
template <unsigned Setter>
unsigned ForEachMember(void* list, int value) {
    unsigned count = 0;
    if (At<unsigned char>(list, 0x0) != 0) {
        const short* member = &At<short>(list, 0x4);
        int i = 0;
        do {
            ::nfs::CodeAt<Member82Fn>(Setter)(*member, value);
            count = At<unsigned char>(list, 0x0);
            ++i;
            ++member;
        } while (i < static_cast<int>(count));
    }
    return count;
}

}  // namespace

// 0x008235D9, 45 bytes. Each member through 0x00826131 (the block +0x4C of
// the 0x5C-byte record, when held). The count is re-read every turn.
// Cdecl, two words, `ret`.
unsigned SetMembers_8235d9(void* list, int value) {
    return ForEachMember<0x00826131u>(list, value);
}

// 0x00823654, 45 bytes. Each member through 0x0082621F (SetLevel). The
// count is re-read every turn. Cdecl, two words, `ret`.
unsigned SetMemberLevels_823654(void* list, int value) {
    return ForEachMember<0x0082621fu>(list, value);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x008235d9, nfs::audio::SetMembers_8235d9);
NFS_DIAGNOSTIC_CODE(0x008235d9, nfs::audio::SetMembers_8235d9);
NFS_BIND_CODE(0x00823654, nfs::audio::SetMemberLevels_823654);
NFS_DIAGNOSTIC_CODE(0x00823654, nfs::audio::SetMemberLevels_823654);
