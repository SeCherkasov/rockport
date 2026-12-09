#include "game/frontend/garage/customization_mode.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// 0x007A50E0 -- turn one binding code into the internal action id it stands
// for and post it, or, for the six codes that name a group, post every code in
// that group in turn.
//
// thiscall, `ret 0x4`: one stack argument, the code. `this` arrives in ecx and
// is moved to edi at the top -- and that is the only thing that ever happens to
// it. The body never dereferences it; edi exists so that the recursive calls
// can put it back in ecx. It is carried here for the same reason.
//
// It answers a byte and every caller reads it. The recursion tests `al` after
// each `call`, 0x007BB560 does `test al,al ; je`, and 0x007B1210 returns it
// straight up to its own caller. Two of the exits leave `mov al,0x1` and one
// leaves `setne al`; the rest leave whatever 0x00576800 answered, and that
// function ends on `sbb eax,eax ; inc eax`, so it is a 0 or a 1 as well. A
// `void` replacement here is the failure `make retval` exists for.
//
// The answer is "stop": every fan-out below aborts on the first non-zero.
//
// -- the dispatch ------------------------------------------------------------
//
// MSVC compiled one switch into a tree of range tests over five jump tables at
// 0x007A5498, 0x007A54AC, 0x007A54C4, 0x007A54DC and 0x007A54F8, plus a sixth
// at 0x007A5508 behind the 252-byte index table at 0x007A5528. All six were
// read out of the image rather than guessed -- the entries are not in the order
// of the labels in memory, and the last table's default byte is 7, which is the
// unhandled exit and not one of the seven real cases.
//
// Every range test is unsigned after a subtraction, so a code below the range's
// floor wraps to a huge number and lands in the default. That is the same
// behaviour a plain `switch` gives and it is written as one.
//
// -- the tail ----------------------------------------------------------------
//
// Every id-carrying case falls into the same six instructions at 0x007A5437:
//
//   flags = *(int*)(ds:0x0091CF90 + 0x12C)
//   if (flags & 1)
//       mode = 0x00575B00() != 0 ? 10 : 2
//   else if ((flags & 8) == 0)  mode = 1
//   else                        mode = (flags & 0x20) ? 4 : 1
//   return 0x00576800(mode, id, -2)
//
// 0x00575B00 is `mov al,ds:0x0091D3D0 ; ret` -- cdecl, no arguments, a byte in
// al -- and the two-way choice on it is spelled `neg al ; sbb eax,eax ; and
// eax,8 ; add eax,2`, which is 10 for non-zero and 2 for zero. The two `push`
// instructions sitting between the `neg` and the `sbb` do not touch the flags,
// which is the only reason that spelling works; it is written out here as the
// choice it is.
//
// The second arm reads the same field a second time as a full word and then
// tests only `al`, so both tests are on the low byte.
//
// 0x00576800 is cdecl with three stack arguments, `(mode, id, -2)`, and the
// three are pushed right to left.
//
// -- the fan-outs ------------------------------------------------------------
//
//   0x103 -> 0x702 .. 0x70B
//   0x302 -> 0x402 .. 0x409
//   0x801 -> 0x101 .. 0x105
//   0x802 -> 0x201 .. 0x207
//   0x803 -> 0x301 .. 0x307
//   0x305 -> 0x501, then 0x505, then 0x503, and the answer is `setne` of the
//            third rather than the third itself
//
// Each is a loop of recursive calls that stops on the first non-zero answer and
// answers 1 when it stops. When it runs to the end the answer is whatever the
// last call gave, which the loop has already established is zero.
//
// The recursion goes through the address, not through the C++ name. The
// original calls 0x007A50E0, and a neighbouring plugin that has hooked that
// address must keep getting control; calling ourselves by name would step over
// it. That the address is one we replace ourselves is the point -- ::nfs::CodeAt
// reaches the address, which is what the original does.

namespace nfs::frontend {
namespace {

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x007A50E0 through the address, for the reason above.
inline unsigned char Again(void* self, int code) {
    return ::nfs::CodeAt<unsigned char NFS_THISCALL(void*, int)>(0x007a50e0u)(
        self, code);
}

// The tail at 0x007A5437.
inline unsigned char Post(int id) {
    const unsigned base = Global<unsigned>(NFS_AT(bss_0091CF90));
    const unsigned char low = *reinterpret_cast<const unsigned char*>(base +
                                                                      0x12cu);
    int mode;
    if ((low & 0x01u) != 0) {
        // 0x00575B00 -- cdecl, no arguments, a byte in al.
        const unsigned char raised =
            ::nfs::frontend::customization_mode::IsBackRoom();
        mode = (raised != 0) ? 10 : 2;
    } else if ((low & 0x08u) == 0) {
        mode = 1;
    } else {
        mode = ((low & 0x20u) != 0) ? 4 : 1;
    }
    // 0x00576800 -- cdecl, three stack arguments.
    return ::nfs::CodeAt<unsigned char(int, int, int)>(0x00576800u)(mode, id,
                                                                    -2);
}

// One fan-out: every code from `first` to `last`, stopping on the first that
// answers non-zero.
inline unsigned char Sweep(void* self, int first, int last) {
    unsigned char answer = 0;
    for (int code = first; code <= last; ++code) {
        answer = Again(self, code);
        if (answer != 0) {
            return 1;
        }
    }
    return answer;
}

}  // namespace

unsigned char NFS_THISCALL DispatchBindingCode_7a50e0(void* self, int code) {
    switch (code) {
        case 0x101: return Post(0x0b);
        case 0x102: return Post(0x0c);
        case 0x104: return Post(0x0e);
        case 0x105: return Post(0x0f);

        case 0x201: return Post(0x08);
        case 0x202: return Post(0x07);
        case 0x203: return Post(0x06);
        case 0x204: return Post(0x0a);
        case 0x205: return Post(0x04);
        case 0x206: return Post(0x05);
        case 0x207: return Post(0x09);

        case 0x301: return Post(0x17);
        case 0x303: return Post(0x18);
        case 0x304: return Post(0x12);
        case 0x306: return Post(0x2b);
        case 0x307: return Post(0x11);

        case 0x402: return Post(0x23);
        case 0x403: return Post(0x24);
        case 0x404: return Post(0x25);
        case 0x405: return Post(0x26);
        case 0x406: return Post(0x27);
        case 0x407: return Post(0x28);
        case 0x408: return Post(0x29);
        case 0x409: return Post(0x2a);

        case 0x501:
        case 0x502: return Post(0x2c);

        case 0x503:
        case 0x504:
        case 0x601:
        case 0x602:
        case 0x603:
        case 0x604:
        case 0x605:
        case 0x606: return Post(0x2e);

        case 0x505:
        case 0x506: return Post(0x30);

        case 0x702: return Post(0x19);
        case 0x703: return Post(0x1a);
        case 0x704: return Post(0x1b);
        case 0x705: return Post(0x1c);
        case 0x706: return Post(0x1d);
        case 0x707: return Post(0x1e);
        case 0x708: return Post(0x1f);
        case 0x709: return Post(0x20);
        case 0x70a: return Post(0x21);
        case 0x70b: return Post(0x22);

        case 0x103: return Sweep(self, 0x702, 0x70b);
        case 0x302: return Sweep(self, 0x402, 0x409);
        case 0x801: return Sweep(self, 0x101, 0x105);
        case 0x802: return Sweep(self, 0x201, 0x207);
        case 0x803: return Sweep(self, 0x301, 0x307);

        case 0x305: {
            if (Again(self, 0x501) != 0) {
                return 1;
            }
            if (Again(self, 0x505) != 0) {
                return 1;
            }
            // `test al,al ; setne al` -- the answer is the flag, not the value.
            return (Again(self, 0x503) != 0) ? 1 : 0;
        }

        default:
            break;
    }
    return 1;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a50e0, nfs::frontend::DispatchBindingCode_7a50e0);
NFS_DIAGNOSTIC_CODE(0x007a50e0, nfs::frontend::DispatchBindingCode_7a50e0);
