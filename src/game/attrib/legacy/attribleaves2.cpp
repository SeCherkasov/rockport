#include "core/hook.h"
#include "core/original.h"

// Unreferenced leaves of zAttribSys.obj (the EA translation unit is the
// only witness of their subsystem; nothing in the image calls them).

namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00452530, 6 bytes. Self-relative pointer: this plus the word at +0x4.
// Thiscall, no stack words, `ret`.
void* NFS_THISCALL SelfRelative_452530(void* self) {
    return static_cast<unsigned char*>(self) + At<unsigned>(self, 0x4u);
}

// 0x00452580, 23 bytes. Address of entry `index` of a packed block: the
// count at +0x8, the offset table at +0xC, entry = this + 0xC + table[
// index + count] + count * 8. Thiscall, one stack word, `ret 0x4`.
void* NFS_THISCALL Entry_452580(void* self, unsigned index) {
    const unsigned count = At<unsigned>(self, 0x8u);
    const unsigned offset = At<unsigned>(self, 0xcu + (index + count) * 4u);
    return static_cast<unsigned char*>(self) + 0xcu + offset + count * 8u;
}

// 0x004530D0, 10 bytes. Empty ring: +0x0 cleared, +0x4 points at itself.
// Thiscall, no stack words, `ret`.
void NFS_THISCALL Reset_4530d0(void* self) {
    At<unsigned>(self, 0x0u) = 0u;
    At<void*>(self, 0x4u) = self;
}

// 0x00453340, 17 bytes. The larger of two unsigned words by pointer: the
// first unless it is below the second (`jae` keeps the first on ties).
// Cdecl, `ret`.
const unsigned* Larger_453340(const unsigned* first, const unsigned* second) {
    return *first < *second ? second : first;
}

// 0x00453800, 11 bytes. Bit 1 of the byte at +0xE. Thiscall, `ret`.
unsigned NFS_THISCALL Flag_453800(void* self) {
    return (static_cast<unsigned>(At<unsigned char>(self, 0xeu)) >> 1) & 1u;
}

// 0x0045C7B0, 13 bytes. Arithmetic shift right by 17, masked by 0x1FFC.
// Cdecl, `ret`.
int Field_45c7b0(int value) {
    return (value >> 0x11) & 0x1ffc;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00452530, nfs::attrib::SelfRelative_452530);
NFS_DIAGNOSTIC_CODE(0x00452530, nfs::attrib::SelfRelative_452530);
NFS_BIND_CODE(0x00452580, nfs::attrib::Entry_452580);
NFS_DIAGNOSTIC_CODE(0x00452580, nfs::attrib::Entry_452580);
NFS_BIND_CODE(0x004530d0, nfs::attrib::Reset_4530d0);
NFS_DIAGNOSTIC_CODE(0x004530d0, nfs::attrib::Reset_4530d0);
NFS_BIND_CODE(0x00453340, nfs::attrib::Larger_453340);
NFS_DIAGNOSTIC_CODE(0x00453340, nfs::attrib::Larger_453340);
NFS_BIND_CODE(0x00453800, nfs::attrib::Flag_453800);
NFS_DIAGNOSTIC_CODE(0x00453800, nfs::attrib::Flag_453800);
NFS_BIND_CODE(0x0045c7b0, nfs::attrib::Field_45c7b0);
NFS_DIAGNOSTIC_CODE(0x0045c7b0, nfs::attrib::Field_45c7b0);
