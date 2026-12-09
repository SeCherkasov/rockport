#include "game/thread/system_mutex.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// Unreferenced leaves of zEAXSound.obj (the EA translation unit is the only
// witness of their subsystem; nothing in the image calls them).

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x004AB780, 12 bytes. Whether the word at +0x228 is zero. The original
// sets only al over the loaded word; the full 0/1 is handed back. Thiscall,
// `ret`.
unsigned NFS_THISCALL IsEmpty_4ab780(void* self) {
    return At<unsigned>(self, 0x228u) == 0u ? 1u : 0u;
}

// 0x007EC1A7, RealSystem::Mutex::Create: thiscall, no stack words, `ret`.
using Create4ac110Fn = void NFS_THISCALL(void* self);

// 0x004AC110, 8 bytes. Creates the mutex of this (0x007EC1A7, this passed
// through in ecx) and answers true. Thiscall, `ret`.
unsigned NFS_THISCALL Create_4ac110(void* self) {
    ::nfs::thread::SystemMutex::Initialize(self);
    return 1u;
}

// 0x004AC2B0, 6 bytes. Product of the floats at +0x10 and +0x0, left wide
// as `fmul` leaves it before the `ret`. Thiscall, `ret`.
long double NFS_THISCALL Product_4ac2b0(void* self) {
    return static_cast<long double>(At<float>(self, 0x10u)) *
           At<float>(self, 0x0u);
}

// 0x004AC3B0, 13 bytes. Address of word `index` of the array at +0xC.
// Thiscall, one stack word, `ret 0x4`.
unsigned* NFS_THISCALL Element_4ac3b0(void* self, unsigned index) {
    return At<unsigned*>(self, 0xcu) + index;
}

// 0x004D26F0, 17 bytes. The float at +0xC4 of record `index` (0x44 bytes
// each). Thiscall, one stack word, `ret 0x4`.
float NFS_THISCALL Level_4d26f0(void* self, unsigned index) {
    return At<float>(self, index * 0x44u + 0xc4u);
}

// 0x004D2A30, 10 bytes. Seven bits from bit 4 of the word at +0x20 (`sar`,
// then masked). Thiscall, `ret`.
int NFS_THISCALL Field_4d2a30(void* self) {
    return (At<int>(self, 0x20u) >> 4) & 0x7f;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004ab780, nfs::audio::IsEmpty_4ab780);
NFS_DIAGNOSTIC_CODE(0x004ab780, nfs::audio::IsEmpty_4ab780);
NFS_BIND_CODE(0x004ac110, nfs::audio::Create_4ac110);
NFS_DIAGNOSTIC_CODE(0x004ac110, nfs::audio::Create_4ac110);
NFS_BIND_CODE(0x004ac2b0, nfs::audio::Product_4ac2b0);
NFS_DIAGNOSTIC_CODE(0x004ac2b0, nfs::audio::Product_4ac2b0);
NFS_BIND_CODE(0x004ac3b0, nfs::audio::Element_4ac3b0);
NFS_DIAGNOSTIC_CODE(0x004ac3b0, nfs::audio::Element_4ac3b0);
NFS_BIND_CODE(0x004d26f0, nfs::audio::Level_4d26f0);
NFS_DIAGNOSTIC_CODE(0x004d26f0, nfs::audio::Level_4d26f0);
NFS_BIND_CODE(0x004d2a30, nfs::audio::Field_4d2a30);
NFS_DIAGNOSTIC_CODE(0x004d2a30, nfs::audio::Field_4d2a30);
