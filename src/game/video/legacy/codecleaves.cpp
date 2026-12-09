#include "core/hook.h"
#include "core/original.h"

// Leaves of EA library unit 14, the video codec library
// (video/lib14helpers.cpp, video/codecrings.cpp). Only 0x00808F07 is
// reached (as the routine stored at 0x009C6A80 by video/decoderroutines.cpp);
// nothing in the image calls the others or holds their address, so their
// placement is by the unit. Belongs next to video/codecrings.cpp.

namespace nfs::video {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// The function pointer at +0x04: cdecl, five words (`add esp,0x14` after
// the call); its answer stays in eax.
using Call7f7800Fn = unsigned(unsigned, unsigned, unsigned, unsigned,
                              unsigned);

// 0x007F7800, 28 bytes. Calls the function pointer at +0x04 of `this` with
// the five stack words in their order and answers what it answers.
// Thiscall, five words, `ret 0x14`.
unsigned NFS_THISCALL CallHeld_7f7800(void* self, unsigned a, unsigned b,
                                      unsigned c, unsigned d, unsigned e) {
    return At<Call7f7800Fn*>(self, 0x4u)(a, b, c, d, e);
}

// 0x007F7846, 14 bytes. Stores its one word at +0x00 of `this` and answers
// `this`. Thiscall, one word, `ret 0x4`.
void* NFS_THISCALL StoreFirst_7f7846(void* self, unsigned word) {
    At<unsigned>(self, 0x0u) = word;
    return self;
}

// 0x007F9B5A, 20 bytes. Puts 2 at +0x0C and clears +0x00, +0x04 and +0x08;
// answers `this`. Thiscall, no stack words, `ret`.
void* NFS_THISCALL Reset_7f9b5a(void* self) {
    At<unsigned>(self, 0xcu) = 2u;
    At<unsigned>(self, 0x0u) = 0u;
    At<unsigned>(self, 0x4u) = 0u;
    At<unsigned>(self, 0x8u) = 0u;
    return self;
}

// 0x00808F07, 55 bytes. The filter-limit routine the decoder keeps at
// 0x009C6A80 (called as `(context, step)` by video/setlimit.cpp, which
// stores the answer at +0x38). The 32-byte aligned block at (+0x3C of
// `object`) + 0x400: words 0 and 1 get `value` in both halves (`imul
// ecx,ecx,0x10001`), words 2 and 3 get 0x00010001, words 4 and 5 get
// 0x00040004. Answers the block -- the callers read eax. Cdecl, two words,
// `ret`.
unsigned* FillLimits_808f07(void* object, unsigned value) {
    unsigned* const block = reinterpret_cast<unsigned*>(
        (At<unsigned>(object, 0x3cu) + 0x400u) & 0xffffffe0u);
    const unsigned both = value * 0x10001u;
    block[1] = both;
    block[0] = both;
    block[3] = 0x10001u;
    block[2] = 0x10001u;
    block[5] = 0x40004u;
    block[4] = 0x40004u;
    return block;
}

// Slots 0x0C and 0x10 of the interface held at +0x14: the interface in
// ecx; the caller's stack words pass through the bare tail jump untouched,
// and so does the answer.
using Slot7f75cdFn = void NFS_THISCALL(void* self);

// 0x007F75CD, 8 bytes. `mov ecx,[ecx+0x14]; mov eax,[ecx]; jmp [eax+0xC]`:
// a relay to slot 0x0C of the interface at +0x14. Thiscall, the stack is
// the slot's.
void NFS_THISCALL Relay_7f75cd(void* self) {
    void* const inner = At<void*>(self, 0x14u);
    Slot<Slot7f75cdFn>(inner, 0xcu)(inner);
}

// 0x007F75D5, 8 bytes. The same relay to slot 0x10.
void NFS_THISCALL Relay_7f75d5(void* self) {
    void* const inner = At<void*>(self, 0x14u);
    Slot<Slot7f75cdFn>(inner, 0x10u)(inner);
}

// 0x007FAA39 (video/codecrings.cpp): both words of `this` set to 7, the 7
// answered. 0x007FA22B and 0x007FA34B are the same nine bytes (`push 7;
// pop eax; mov [ecx],eax; mov [ecx+0x4],eax; ret`), registered below on
// that body.
unsigned NFS_THISCALL Poison7_7faa39(void* self);

}  // namespace nfs::video

NFS_BIND_CODE(0x007f7800, nfs::video::CallHeld_7f7800);
NFS_DIAGNOSTIC_CODE(0x007f7800, nfs::video::CallHeld_7f7800);
NFS_BIND_CODE(0x007f7846, nfs::video::StoreFirst_7f7846);
NFS_DIAGNOSTIC_CODE(0x007f7846, nfs::video::StoreFirst_7f7846);
NFS_BIND_CODE(0x007f9b5a, nfs::video::Reset_7f9b5a);
NFS_DIAGNOSTIC_CODE(0x007f9b5a, nfs::video::Reset_7f9b5a);
NFS_BIND_CODE(0x00808f07, nfs::video::FillLimits_808f07);
NFS_DIAGNOSTIC_CODE(0x00808f07, nfs::video::FillLimits_808f07);
NFS_BIND_CODE(0x007f75cd, nfs::video::Relay_7f75cd);
NFS_DIAGNOSTIC_CODE(0x007f75cd, nfs::video::Relay_7f75cd);
NFS_BIND_CODE(0x007f75d5, nfs::video::Relay_7f75d5);
NFS_DIAGNOSTIC_CODE(0x007f75d5, nfs::video::Relay_7f75d5);
NFS_BIND_CODE(0x007fa22b, nfs::video::Poison7_7faa39);
NFS_DIAGNOSTIC_CODE(0x007fa22b, nfs::video::Poison7_7faa39);
NFS_BIND_CODE(0x007fa34b, nfs::video::Poison7_7faa39);
NFS_DIAGNOSTIC_CODE(0x007fa34b, nfs::video::Poison7_7faa39);
