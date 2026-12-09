#include "core/hook.h"
#include "game/world/vehicles/car_state_record.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// Small members of the world code (zWorld) with no caller left in the
// image: table and field readers, two toggles, a wrapped index and a
// constructor front.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00732DC0, 18 bytes. Stores the second word into the word `index` of
// the array at +0x13C. thiscall, two stack words, `ret 8`.
void NFS_THISCALL SetEntry_732dc0(void* self, int index, unsigned value) {
    At<unsigned>(self, index * 4 + 0x13c) = value;
}

// 0x00733170, 17 bytes. The next index of a 32-entry ring: index + 1, or 0
// once that reaches 32 (signed, `setge`). cdecl, one word, `ret`.
int NextIndex_733170(int index) {
    const int next = index + 1;
    return next >= 0x20 ? 0 : next;
}

// 0x00733250, 15 bytes. The halfword `index` of the array at +0x122C, in
// ax. thiscall, one stack word, `ret 4`.
short NFS_THISCALL Entry_733250(void* self, int index) {
    return At<short>(self, index * 2 + 0x122c);
}

// 0x00733290, 13 bytes. The word at +0x125C (`fild`) times the float at
// 0x00890984, left wide in st(0). thiscall, no stack words, `ret`.
long double NFS_THISCALL Scaled_733290(void* self) {
    return static_cast<long double>(At<int>(self, 0x125c)) *
           NFS_OBJ(sharedQuarterMillisecond);
}

// 0x00733D20, 14 bytes. The word at +0x24 becomes 1 if it was 0, else 0;
// answers the new word. thiscall, no stack words, `ret`.
int NFS_THISCALL Toggle_733d20(void* self) {
    const int flipped = At<int>(self, 0x24) == 0 ? 1 : 0;
    At<int>(self, 0x24) = flipped;
    return flipped;
}

// 0x00733D70, 12 bytes. The byte at +0x03 becomes 1 if it was 0, else 0;
// answers it in al. thiscall, no stack words, `ret`.
unsigned char NFS_THISCALL Toggle_733d70(void* self) {
    const unsigned char flipped = At<unsigned char>(self, 0x3) == 0 ? 1 : 0;
    At<unsigned char>(self, 0x3) = flipped;
    return flipped;
}

// 0x00733F30, 8 bytes. 0x00733EC0 (world/construct.cpp, thiscall, no
// stack words; the original leans on it leaving ecx alone) on this;
// answers this. thiscall, no stack words, `ret`.

void* NFS_THISCALL Construct_733f30(void* self) {
    ::nfs::world::CarStateRecord::Initialize(static_cast<::nfs::world::CarStateRecord*>(self));
    return self;
}

// 0x00735150, 9 bytes. The word at +0x1228; the stack word is not read.
// thiscall, one stack word, `ret 4`.
unsigned NFS_THISCALL Field_735150(void* self, unsigned) {
    return At<unsigned>(self, 0x1228);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00732dc0, nfs::world::SetEntry_732dc0);
NFS_DIAGNOSTIC_CODE(0x00732dc0, nfs::world::SetEntry_732dc0);
NFS_BIND_CODE(0x00733170, nfs::world::NextIndex_733170);
NFS_DIAGNOSTIC_CODE(0x00733170, nfs::world::NextIndex_733170);
NFS_BIND_CODE(0x00733250, nfs::world::Entry_733250);
NFS_DIAGNOSTIC_CODE(0x00733250, nfs::world::Entry_733250);
NFS_BIND_CODE(0x00733290, nfs::world::Scaled_733290);
NFS_DIAGNOSTIC_CODE(0x00733290, nfs::world::Scaled_733290);
NFS_BIND_CODE(0x00733d20, nfs::world::Toggle_733d20);
NFS_DIAGNOSTIC_CODE(0x00733d20, nfs::world::Toggle_733d20);
NFS_BIND_CODE(0x00733d70, nfs::world::Toggle_733d70);
NFS_DIAGNOSTIC_CODE(0x00733d70, nfs::world::Toggle_733d70);
NFS_BIND_CODE(0x00733f30, nfs::world::Construct_733f30);
NFS_DIAGNOSTIC_CODE(0x00733f30, nfs::world::Construct_733f30);
NFS_BIND_CODE(0x00735150, nfs::world::Field_735150);
NFS_DIAGNOSTIC_CODE(0x00735150, nfs::world::Field_735150);
