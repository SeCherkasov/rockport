#include "game/audio/voices/voice_description_table.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// Entries of the parameter handler table at 0x0090BBC0 (cdecl: the
// parameter record and the new value). 0x0081A330 walks the 0xC-byte
// entries from +0x1C of its argument and calls the entry's kind byte
// through the table with the record on its stack and the entry's +0x8;
// it does not read the answer. Each handler clamps the value (signed
// compares) and stores it into one field of the record. The neighbouring
// table 0x0090BB90 of the voice records is audio/voicesetters.cpp.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// Below the floor gives the floor, above the ceiling the ceiling
// (`jl`/`jg`, signed).
int Clamp(int value, int floor, int ceiling) {
    if (value < floor) {
        return floor;
    }
    if (value > ceiling) {
        return ceiling;
    }
    return value;
}

}  // namespace

// 0x0081A218, 32 bytes (table slot 0). The value clamped to 0..0xFFFF
// becomes the word at +0xC. cdecl, two words, bare `ret`.
void SetWordC_81a218(void* record, int value) {
    At<unsigned short>(record, 0xc) =
        static_cast<unsigned short>(Clamp(value, 0, 0xffff));
}

// 0x0081A259, 33 bytes (table slot 2). The value clamped to 0..0x7FFF,
// shifted right by 8 (`sar`), becomes the byte at +0x0. cdecl, two words,
// bare `ret`.
void SetByte0_81a259(void* record, int value) {
    At<unsigned char>(record, 0x0) =
        static_cast<unsigned char>(Clamp(value, 0, 0x7fff) >> 8);
}

// 0x0081A288, 35 bytes (table slot 4). The value clamped to
// -0x4000..0x3FFF becomes the word at +0xA. cdecl, two words, bare `ret`.
void SetWordA_81a288(void* record, int value) {
    At<unsigned short>(record, 0xa) =
        static_cast<unsigned short>(Clamp(value, -0x4000, 0x3fff));
}

// 0x0081A2CD, 32 bytes (table slot 6). The value clamped to 0..0xFFFF
// becomes the word at +0x14. cdecl, two words, bare `ret`.
void SetWord14_81a2cd(void* record, int value) {
    At<unsigned short>(record, 0x14) =
        static_cast<unsigned short>(Clamp(value, 0, 0xffff));
}

// 0x0081A30D, 34 bytes (table slot 8). The value clamped to 0..0x7FFF,
// shifted right by 8 (`sar`), becomes the byte at +0x4. cdecl, two words,
// bare `ret`.
void SetByte4_81a30d(void* record, int value) {
    At<unsigned char>(record, 0x4) =
        static_cast<unsigned char>(Clamp(value, 0, 0x7fff) >> 8);
}

// 0x0081F39D VoiceDescriptionTable::StopGroup (audio/devicetables.cpp): cdecl, one word.

// 0x0081A394, 14 bytes. The entry at 0x0090BC00, next to the walker
// 0x0081A330: stops everything on the handle at +0x8 of its argument
// (0x0081F39D) and answers what that answers. cdecl, one word, bare `ret`.
int Stop_81a394(void* entry) {
    return ::nfs::audio::VoiceDescriptionTable::StopGroup(At<int>(entry, 0x8));
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081a218, nfs::audio::SetWordC_81a218);
NFS_DIAGNOSTIC_CODE(0x0081a218, nfs::audio::SetWordC_81a218);
NFS_BIND_CODE(0x0081a259, nfs::audio::SetByte0_81a259);
NFS_DIAGNOSTIC_CODE(0x0081a259, nfs::audio::SetByte0_81a259);
NFS_BIND_CODE(0x0081a288, nfs::audio::SetWordA_81a288);
NFS_DIAGNOSTIC_CODE(0x0081a288, nfs::audio::SetWordA_81a288);
NFS_BIND_CODE(0x0081a2cd, nfs::audio::SetWord14_81a2cd);
NFS_DIAGNOSTIC_CODE(0x0081a2cd, nfs::audio::SetWord14_81a2cd);
NFS_BIND_CODE(0x0081a30d, nfs::audio::SetByte4_81a30d);
NFS_DIAGNOSTIC_CODE(0x0081a30d, nfs::audio::SetByte4_81a30d);
NFS_BIND_CODE(0x0081a394, nfs::audio::Stop_81a394);
NFS_DIAGNOSTIC_CODE(0x0081a394, nfs::audio::Stop_81a394);
