#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
}  // namespace nfs::world



// Small members of the track code (zTrack) with no caller left in the
// image: offsets inside a record, an empty ring, a cleared box and a
// quaternion blend.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00722920, 7 bytes. This plus the signed halfword at +0x42. thiscall,
// no stack words, `ret`.
void* NFS_THISCALL Tail_722920(void* self) {
    return static_cast<unsigned char*>(self) + At<short>(self, 0x42);
}

// 0x00722960, 7 bytes. The word +0x08 plus the word +0x04. thiscall, no
// stack words, `ret`.
unsigned NFS_THISCALL End_722960(void* self) {
    return At<unsigned>(self, 0x8) + At<unsigned>(self, 0x4);
}

// 0x00732170, 18 bytes. Clears the four words at `box`, first to last.
// cdecl, one word, `ret`.
void Clear_732170(unsigned* box) {
    box[0] = 0;
    box[1] = 0;
    box[2] = 0;
    box[3] = 0;
}

// 0x007322A0, 25 bytes. bQuaternion::Slerp (0x00463A20: thiscall on the
// second word, then the first, third and fourth, `ret 0xC`). The float is
// passed on as the word it is, not through the coprocessor. cdecl, four
// words, `ret`.
using Slerp7322a0Fn = void NFS_THISCALL(void* self, void* destination,
                                        const void* other, unsigned along);

void Slerp_7322a0(void* destination, void* from, const void* other,
                  unsigned along) {
    ::nfs::CodeAt<Slerp7322a0Fn>(0x00463a20u)(from, destination, other,
                                              along);
}

// 0x00732340, 8 bytes. Twice the signed halfword at +0x00, plus 2.
// thiscall, no stack words, `ret`.
int NFS_THISCALL Size_732340(void* self) {
    return At<short>(self, 0x0) * 2 + 2;
}

// 0x00732380, 6 bytes. An empty ring: both links point at this. thiscall,
// no stack words, `ret`.
void NFS_THISCALL InitRing_732380(void* self) {
    At<void*>(self, 0x0) = self;
    At<void*>(self, 0x4) = self;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00722920, nfs::world::Tail_722920);
NFS_DIAGNOSTIC_CODE(0x00722920, nfs::world::Tail_722920);
NFS_BIND_CODE(0x00722960, nfs::world::End_722960);
NFS_DIAGNOSTIC_CODE(0x00722960, nfs::world::End_722960);
NFS_BIND_CODE(0x00732170, nfs::world::Clear_732170);
NFS_DIAGNOSTIC_CODE(0x00732170, nfs::world::Clear_732170);
NFS_BIND_CODE(0x007322a0, nfs::world::Slerp_7322a0);
NFS_DIAGNOSTIC_CODE(0x007322a0, nfs::world::Slerp_7322a0);
NFS_BIND_CODE(0x00732340, nfs::world::Size_732340);
NFS_DIAGNOSTIC_CODE(0x00732340, nfs::world::Size_732340);
NFS_BIND_CODE(0x00732380, nfs::world::InitRing_732380);
NFS_DIAGNOSTIC_CODE(0x00732380, nfs::world::InitRing_732380);
