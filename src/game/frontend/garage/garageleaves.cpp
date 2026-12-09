#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
}  // namespace nfs::str



// Unreferenced accessors of unassigned_02.obj and unassigned_05.obj, the
// garage and car-select units whose placed bodies are frontend code; each
// sits between frontend neighbours (frontend/feplayercardb2.cpp,
// frontend/garagegeometry.cpp, frontend/garagemain.cpp,
// frontend/impoundstate.cpp, frontend/garageselection.cpp). The answers
// that the original leaves in al are full 0/1 words here.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007A18B0, 25 bytes. Whether bit `bit` of the word at +0x134 is set
// (`shl edx,cl; test; setne al`). Thiscall, one word, `ret 0x4`.
unsigned NFS_THISCALL HasFlag_7a18b0(void* self, unsigned bit) {
    return (At<unsigned>(self, 0x134) & (1u << (bit & 31u))) != 0 ? 1u
                                                                    : 0u;
}

// 0x007A1950, 8 bytes. Bit 1 of the word at +0x04. Thiscall, `ret`.
unsigned NFS_THISCALL Bit1_7a1950(void* self) {
    return (At<unsigned>(self, 0x4) >> 1) & 1u;
}

// 0x007A1960, 23 bytes. 1 when both bits 0x08 and 0x20 of the word at
// +0x12C are set, else 0 (full eax). Thiscall, `ret`.
unsigned NFS_THISCALL BothFlags_7a1960(void* self) {
    const unsigned flags = At<unsigned>(self, 0x12c);
    if ((flags & 0x8u) == 0 || (flags & 0x20u) == 0) {
        return 0u;
    }
    return 1u;
}

// 0x007A2300, 16 bytes. Clears the word at +0x574 of the object held at
// +0x34; the one stack word is not read. Thiscall, `ret 0x4`.
void NFS_THISCALL Clear_7a2300(void* self, unsigned /*unused*/) {
    At<unsigned>(At<void*>(self, 0x34), 0x574) = 0u;
}

// 0x007A2A60, 14 bytes. Whether the low four bits of the word at +0x20 are
// 3 (`sub al,3; neg al; sbb eax,eax; inc eax`). Thiscall, `ret`.
unsigned NFS_THISCALL IsStateThree_7a2a60(void* self) {
    return (At<unsigned>(self, 0x20) & 0xfu) == 3u ? 1u : 0u;
}

// 0x007A2AC0, 13 bytes. Keeps the low four bits of the word at +0x20 and
// sets 0x20 over them. Thiscall, `ret`.
void NFS_THISCALL MarkTwenty_7a2ac0(void* self) {
    At<unsigned>(self, 0x20) = (At<unsigned>(self, 0x20) & 0xfu) | 0x20u;
}

// 0x007A2AE0, 13 bytes. The same with 0x10. Thiscall, `ret`.
void NFS_THISCALL MarkSixteen_7a2ae0(void* self) {
    At<unsigned>(self, 0x20) = (At<unsigned>(self, 0x20) & 0xfu) | 0x10u;
}

// 0x007A2B70, 12 bytes. Toggles the byte at +0x14 between 0 and 1 (`sete`)
// and leaves the new value in al. Thiscall, `ret`.
unsigned char NFS_THISCALL Toggle_7a2b70(void* self) {
    const unsigned char toggled =
        At<unsigned char>(self, 0x14) == 0 ? 1u : 0u;
    At<unsigned char>(self, 0x14) = toggled;
    return toggled;
}

// 0x007A2C10, 15 bytes. The byte at +0x129 cleared, then the byte at +0x11C
// set to 1. Thiscall, `ret`.
void NFS_THISCALL Reset_7a2c10(void* self) {
    At<unsigned char>(self, 0x129) = 0u;
    At<unsigned char>(self, 0x11c) = 1u;
}

// 0x007A3430, 16 bytes. Whether the byte at +0x04 of the object held at
// +0x04 is set. Thiscall, `ret`.
unsigned NFS_THISCALL HeldFlag_7a3430(void* self) {
    return At<unsigned char>(At<void*>(self, 0x4), 0x4) != 0 ? 1u : 0u;
}

// 0x00460CA0 -- bStrNCpy: destination, source, room. Cdecl, `ret`.
using Copy7b3750Fn = char*(char* destination, const char* source, int room);

// 0x007B3750, 35 bytes. Copies the name into the 64 bytes at +0x08
// (bStrNCpy with room 0x40), stores the second word at +0x48 and answers
// the object. Thiscall, two words, `ret 0x8`.
void* NFS_THISCALL Construct_7b3750(void* self, const char* name,
                                    unsigned value) {
    ::nfs::CodeAt<Copy7b3750Fn>(0x00460ca0u)(
        static_cast<char*>(self) + 0x8, name, 0x40);
    At<unsigned>(self, 0x48) = value;
    return self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a18b0, nfs::frontend::HasFlag_7a18b0);
NFS_DIAGNOSTIC_CODE(0x007a18b0, nfs::frontend::HasFlag_7a18b0);
NFS_BIND_CODE(0x007a1950, nfs::frontend::Bit1_7a1950);
NFS_DIAGNOSTIC_CODE(0x007a1950, nfs::frontend::Bit1_7a1950);
NFS_BIND_CODE(0x007a1960, nfs::frontend::BothFlags_7a1960);
NFS_DIAGNOSTIC_CODE(0x007a1960, nfs::frontend::BothFlags_7a1960);
NFS_BIND_CODE(0x007a2300, nfs::frontend::Clear_7a2300);
NFS_DIAGNOSTIC_CODE(0x007a2300, nfs::frontend::Clear_7a2300);
NFS_BIND_CODE(0x007a2a60, nfs::frontend::IsStateThree_7a2a60);
NFS_DIAGNOSTIC_CODE(0x007a2a60, nfs::frontend::IsStateThree_7a2a60);
NFS_BIND_CODE(0x007a2ac0, nfs::frontend::MarkTwenty_7a2ac0);
NFS_DIAGNOSTIC_CODE(0x007a2ac0, nfs::frontend::MarkTwenty_7a2ac0);
NFS_BIND_CODE(0x007a2ae0, nfs::frontend::MarkSixteen_7a2ae0);
NFS_DIAGNOSTIC_CODE(0x007a2ae0, nfs::frontend::MarkSixteen_7a2ae0);
NFS_BIND_CODE(0x007a2b70, nfs::frontend::Toggle_7a2b70);
NFS_DIAGNOSTIC_CODE(0x007a2b70, nfs::frontend::Toggle_7a2b70);
NFS_BIND_CODE(0x007a2c10, nfs::frontend::Reset_7a2c10);
NFS_DIAGNOSTIC_CODE(0x007a2c10, nfs::frontend::Reset_7a2c10);
NFS_BIND_CODE(0x007a3430, nfs::frontend::HeldFlag_7a3430);
NFS_DIAGNOSTIC_CODE(0x007a3430, nfs::frontend::HeldFlag_7a3430);
NFS_BIND_CODE(0x007b3750, nfs::frontend::Construct_7b3750);
NFS_DIAGNOSTIC_CODE(0x007b3750, nfs::frontend::Construct_7b3750);
