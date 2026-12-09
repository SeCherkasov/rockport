#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/widgets/fe_code_list_box.h"

// 0x005BC9B0 -- the seven messages a grid widget answers.
//
// The one caller is 0x005C4670, the widget's message pump, which reaches it
// with `mov ecx,esi; call` and jumps straight past the answer. `this` is only
// ever used for +0x0C, which is the grid the widget draws into; every write
// this body makes lands there and not on the widget.
//
// The message is a record whose first two bytes are the identifier and whose
// payload starts at +0x04. The seven identifiers are two-character codes as
// they lie in memory -- "Cc" 0x6343, "SI" 0x4953, "LD" 0x444C, "Lj" 0x6A4C,
// "Cs" 0x7343, "Lt" 0x744C and "Lv" 0x764C -- and the original tests them as a
// zero-extended word through the usual MSVC ladder, greater-than first and
// then a chain of subtractions. Anything else falls out doing nothing.
//
// "Cs" is the only one that needs a frame: the two payload words are laid out
// as a pair in the eight bytes the original reserves with `sub esp,0x8` and
// the pair is handed over by address.
//
// "Lt" writes +0x68 twice, and the intermediate store is in the original as
// well: the low bit of the field is kept, everything else comes from the
// payload. "Lv" is the only place the payload is read as a float rather than
// as a word, and the two values go to +0x84 and +0x88 through the coprocessor
// the way `fld`/`fld`/`fstp`/`fstp` does it -- the first loaded is the second
// stored.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x005BC9B0, 258 bytes, thiscall (`ret 0x4` -- one stack argument, and ecx
// is read as `this` in the first three instructions).
void NFS_THISCALL ApplyGridMessage(void* self, void* message) {
    void* const grid = At<void*>(self, 0xc);
    const unsigned identifier = At<unsigned short>(message, 0x0);

    switch (identifier) {
        case 0x6343u:  // "Cc"
            static_cast<FECodeListBox*>(grid)->SetRegionWord(
                0u, 0u, At<unsigned>(message, 0x4),
                At<unsigned>(grid, 0x60), At<unsigned>(grid, 0x64));
            return;

        case 0x6a4cu:  // "Lj"
            static_cast<FECodeListBox*>(grid)->SetRegionWord1C(
                0u, 0u, At<unsigned>(message, 0x4),
                At<unsigned>(grid, 0x60), At<unsigned>(grid, 0x64));
            return;

        case 0x7343u: {  // "Cs"
            const unsigned pair[2] = {At<unsigned>(message, 0x4),
                                      At<unsigned>(message, 0x8)};
            static_cast<FECodeListBox*>(grid)->SetRegionPair(
                0u, 0u, pair, At<unsigned>(grid, 0x60),
                At<unsigned>(grid, 0x64));
            return;
        }

        case 0x4953u:  // "SI"
            static_cast<FECodeListBox*>(grid)->SetTextPool(
                At<unsigned>(message, 0x4), At<unsigned>(message, 0x8));
            return;

        case 0x444cu:  // "LD"
            static_cast<void>(static_cast<FECodeListBox*>(grid)->Resize(
                At<unsigned>(message, 0x4), At<unsigned>(message, 0x8)));
            return;

        case 0x744cu: {  // "Lt"
            const unsigned kept = At<unsigned>(grid, 0x68) & 1u;
            At<unsigned>(grid, 0x68) = kept;
            At<unsigned>(grid, 0x68) =
                (At<unsigned>(message, 0x4) & ~1u) | kept;
            return;
        }

        case 0x764cu:  // "Lv"
            At<float>(grid, 0x84) = At<float>(message, 0x4);
            At<float>(grid, 0x88) = At<float>(message, 0x8);
            return;

        default:
            return;
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005bc9b0, nfs::frontend::ApplyGridMessage);
NFS_DIAGNOSTIC_CODE(0x005bc9b0, nfs::frontend::ApplyGridMessage);
