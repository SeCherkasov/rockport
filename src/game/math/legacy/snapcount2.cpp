#include "game/math/legacy/snap_grid.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



// A second unreferenced zMisc.obj leaf over Snap_6548c0 (0x006548C0), the
// twin of SnapCount_654950 in math/snapcount.cpp: the same snapped value
// turned into a whole count of 1/4000 units, which is then spelled out as
// text by 0x006547A0 instead of being stored. Placed by content, next to
// its twin.

namespace nfs::math {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x006548C0 -- the count at `this` snapped to a grid, answered wide.
// Thiscall, one float handed on as its bits (`mov eax,[esp+8]; push eax`),
// `ret 0x4`.
using Snap65c810Fn = long double NFS_THISCALL(int* self, unsigned scaleBits);
// 0x006547A0 -- spell the whole number at ecx into a buffer. Thiscall, the
// buffer and a flags word, `ret 0x8`; reads only the word at ecx.
using Spell65c810Fn = void NFS_THISCALL(int* value, char* out,
                                        unsigned flags);

// 0x0065C810, 53 bytes. The count at `this` becomes the snapped value
// times 4000 (0x00893718) plus one half (0x008933D4), all wide, truncated
// by _ftol (0x007C4B80, only eax read). The original parks the whole
// number in the slot of its own second argument and hands 0x006547A0 its
// address with the buffer (first argument) and the flags (third).
// Thiscall, three words, `ret 0xc`.
void NFS_THISCALL SpellSnapped_65c810(int* self, char* out,
                                      unsigned scaleBits, unsigned flags) {
    int whole = SnappedGridCount(*self, __builtin_bit_cast(float, scaleBits));
    ::nfs::CodeAt<Spell65c810Fn>(0x006547a0u)(&whole, out, flags);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0065c810, nfs::math::SpellSnapped_65c810);
NFS_DIAGNOSTIC_CODE(0x0065c810, nfs::math::SpellSnapped_65c810);
